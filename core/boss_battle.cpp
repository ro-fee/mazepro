#include "boss_battle.h"
#include <QtMath>
#include <climits>
#include <queue>
#include <vector>

// ============================================================
//  多 BOSS 最少回合求解 —— 状态空间 BFS + 分支限界剪枝
// ============================================================
// 问题：玩家有若干带冷却的技能，需依次击败 N 个 BOSS（打完第 i 个才打第 i+1 个），
//       求击败全部 BOSS 的最少回合数，以及每回合该放哪个技能。
//
// 建模思路：把一次战斗的"局面"抽象成一个状态 =（当前正在打第几个 BOSS bi，
//           该 BOSS 剩余血量 hp，所有技能的当前冷却读数 cd[]）。
//           每回合选一个"冷却就绪"的技能释放，就从一个状态转移到另一个状态。
//
// 为什么用 BFS 而非优先队列：每回合恰好+1，故"回合数"就是状态图上的层数/边数，
//           从初始状态做普通 BFS，第一次到达"全部击败"时的层数即为最少回合数（最短路）。
//
// 三个关键编码/工具（下面的 lambda）：
//   encode/decode —— 把技能冷却数组 cd[] 压缩成一个整数 / 还原，作为状态的一部分；
//   tick          —— 释放技能 si 后，推进一回合得到新的冷却状态；
//   mkey          —— 把 (bi, hp, cd) 三元组打包成一维数组下标，作为访问标记与距离表的键。
//
// 剪枝：用"乐观下界"——即便每回合都打出最大伤害 maxDmg，也至少还需
//       ceil(剩余总血量 / maxDmg) 回合，若 已用回合 + 该下界 ≥ 当前已知最优解，则剪掉。

BossResult calculateOptimalStrategy(const QVector<int> &bossHPs,
                                    const QVector<Skill> &skills)
{
    BossResult result;
    result.minRounds = INT_MAX;  // 先置为"无穷大"，表示尚未找到可行解

    int N = bossHPs.size();  // BOSS 个数
    int S = skills.size();   // 技能个数
    if (N == 0 || S == 0) return result;  // 没有 BOSS 或没有技能，无解

    // ---- 冷却状态的"混合进制"编码准备 ----
    // 技能 i 的冷却读数取值范围是 0..maxCD[i]，共 (maxCD[i]+1) 种。
    // 把每个技能当作一个"位"，各位进制不同，用 cdMul[i] 记录第 i 位的权重（位权）。
    QVector<int> maxCD(S);
    for (int i = 0; i < S; ++i) maxCD[i] = skills[i].cooldown;

    int cdMul[8]; // 位权数组（技能数 ≤ 8 足够用）
    int cdN = 1;  // 所有冷却状态的组合总数（各位取值数的乘积）
    for (int i = 0; i < S; ++i) {
        cdMul[i] = cdN;              // 第 i 位的权重 = 前面所有位取值数之积
        cdN *= (maxCD[i] + 1);       // 累乘，得到总组合数
    }

    // 编码：把冷却数组 cd[] 压成一个整数（类似混合进制求值）
    auto encode = [&](const QVector<int> &cd) {
        int v = 0;
        for (int i = 0; i < S; ++i) v += cd[i] * cdMul[i];
        return v;
    };
    // 解码：把整数还原回冷却数组（逐位取余、整除）
    auto decode = [&](int v) {
        QVector<int> cd(S);
        for (int i = 0; i < S; ++i) {
            cd[i] = v % (maxCD[i] + 1);
            v /= (maxCD[i] + 1);
        }
        return cd;
    };
    // 回合推进：本回合释放技能 si 后，计算下一回合的冷却状态
    auto tick = [&](int cdState, int si) {
        QVector<int> cd = decode(cdState);
        // 先把其它技能的旧冷却各减 1（跳过本次释放的 si，避免它先减再被覆盖）
        for (int i = 0; i < S; ++i)
            if (cd[i] > 0 && i != si) cd[i]--;
        // 再把刚释放的技能 si 的冷却置为其满冷却值
        cd[si] = maxCD[si];
        return encode(cd);
    };

    int maxHP = 0;
    for (int hp : bossHPs) maxHP = qMax(maxHP, hp);  // 单个 BOSS 的最大血量（决定 hp 维度大小）
    int totalHP = 0;
    for (int hp : bossHPs) totalHP += hp;            // 所有 BOSS 血量之和（此处备用）

    // ---- 状态键(key)的编码 ----
    // 把三元组 (bi=第几个BOSS, hp=当前BOSS剩余血量, cd=冷却状态) 映射成一维整数下标，
    // 作为 dist / prev 数组的索引。相当于把三维状态展平成一维。
    int hpSlot = maxHP + 1;  // hp 维度大小：0..maxHP 共 maxHP+1 个取值
    auto mkey = [&](int bi, int hp, int cd) {
        // qMax(0,hp) 把负血量归到 0，避免负下标（血量打成负数即视为已击杀，等价 0）
        return ((bi * hpSlot + qMax(0, hp)) * cdN + cd);
    };

    // 三张平铺的一维表，长度 = BOSS数 × 血量档 × 冷却组合数
    int totalKeys = N * hpSlot * cdN;
    std::vector<int> dist(totalKeys, INT_MAX);  // dist[key] = 到达该状态的最少回合数（INT_MAX=未访问）
    std::vector<int> prevKey(totalKeys, -1);    // prevKey[key] = 前驱状态的 key（用于回溯技能序列）
    std::vector<int> prevSkill(totalKeys, -1);  // prevSkill[key]= 从前驱转移到此状态所用的技能索引

    // BFS 初始化：从"打第 0 个 BOSS、其满血、所有技能冷却为 0"的初始状态出发
    std::queue<int> q;
    int startCD = encode(QVector<int>(S, 0));       // 初始冷却全 0
    int startKey = mkey(0, bossHPs[0], startCD);
    dist[startKey] = 0;                             // 起始状态用 0 回合到达
    q.push(startKey);

    int maxDmg = 0;
    for (auto &s : skills) maxDmg = qMax(maxDmg, s.damage);  // 单回合最大可能伤害，用于下界估计

    while (!q.empty()) {
        int key = q.front(); q.pop();
        int r = dist[key];   // 到达当前状态已用的回合数

        // 从一维 key 反解出三元组 (bi, hp, cd)（与 mkey 的打包顺序对应）
        int cd = key % cdN;
        int tmp = key / cdN;
        int hp = tmp % hpSlot;
        int bi = tmp / hpSlot;

        // 剪枝一：若当前回合数已不小于已知最优解，这条路径不可能更优，放弃
        if (r >= result.minRounds) continue;

        // 剪枝二（乐观下界）：估计打完"当前BOSS剩余血 + 后续所有BOSS血量"至少还要几回合。
        // 即使每回合都造成最大伤害 maxDmg，也需 ceil(剩余总血 / maxDmg) 回合。
        // 若 已用回合 + 该乐观下界 ≥ 当前最优解，则此状态毫无希望，剪掉。
        int remainHP = hp;
        for (int b = bi + 1; b < N; ++b) remainHP += bossHPs[b];  // 加上尚未开打的后续 BOSS
        if (r + qCeil((double)remainHP / maxDmg) >= result.minRounds)
            continue;

        QVector<int> cdv = decode(cd);  // 解出当前各技能冷却读数，判断哪些可用

        // 枚举本回合可释放的每一个技能（分支：一个 for 分支对应一种决策）
        for (int si = 0; si < S; ++si) {
            if (cdv[si] > 0) continue;  // 技能 si 仍在冷却中，本回合不能用

            int nh = hp - skills[si].damage;  // 释放 si 后当前 BOSS 的剩余血量
            int ncd = tick(cd, si);           // 推进一回合后的新冷却状态
            int nbi = bi;                     // 下一状态的 BOSS 序号（默认还是同一个）
            int nr = r + 1;                   // 回合数 +1

            if (nh <= 0) {
                // 当前 BOSS 被击败
                if (bi + 1 >= N) {
                    // 且它是最后一个 BOSS —— 全部通关！更新最优解
                    if (nr < result.minRounds) {
                        result.minRounds = nr;
                        result.skillSequence.clear();
                        // 回溯技能序列：本回合技能是 si，再沿 prev 链把之前每回合的技能依次前插
                        result.skillSequence.append(si);
                        int ck = key;
                        while (prevKey[ck] >= 0) {
                            result.skillSequence.prepend(prevSkill[ck]);
                            ck = prevKey[ck];
                        }
                    }
                    continue;  // 已通关，不再从"终态"往下扩展
                }
                // 还有下一个 BOSS：切换到下一个，血量重置为其满血
                nbi = bi + 1;
                nh = bossHPs[nbi];
            }

            // 计算后继状态的 key；若能用更少回合到达它（BFS 中即"首次到达"），则记录并入队
            int nkey = mkey(nbi, nh, ncd);
            if (nr < dist[nkey]) {
                dist[nkey] = nr;          // 更新最少回合数
                prevKey[nkey] = key;      // 记录前驱，供回溯
                prevSkill[nkey] = si;     // 记录此步所用技能
                q.push(nkey);
            }
        }
    }

    if (result.minRounds < INT_MAX) {
        // 找到了可行解，填写两个建议参数：
        // 建议限定回合数 = ceil(最少回合数 / 2) + 1（给玩家留一定裕量，又不至太宽松）
        result.suggestedRounds = (result.minRounds + 1) / 2 + 1;
        // 复活金币此处先置 0；真正的复活消耗由界面依据迷宫主干路上的金币/陷阱资源计算后填入
        result.reviveCost = 0;
    }

    return result;  // minRounds 仍为 INT_MAX 则表示无法击败（如所有技能伤害为 0）
}
