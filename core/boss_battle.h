#ifndef BOSS_BATTLE_H
#define BOSS_BATTLE_H

#include <QString>
#include <QVector>

// 技能定义结构体：描述 AI 玩家可释放的一个技能
struct Skill {
    QString name;      // 技能名称（如"技能1""火球术"）
    int damage;        // 技能伤害值（每次命中对 BOSS 造成的固定伤害）
    int cooldown;      // 冷却回合数（0 表示无冷却，可连续释放；k 表示用后 k 回合内不可再用）
};

// BOSS配置结构体：一次 BOSS 战的完整参数
// 说明：早期版本只支持单个 BOSS，故保留 hp / bossAttackDmg 等旧字段以兼容；
//       现版本用 bArray 支持"多个 BOSS 依次挑战"。
struct BossConfig {
    QString name;            // BOSS名称（多 BOSS 时通常取第一个的名字）
    int hp;                  // BOSS血量（首个BOSS，兼容旧代码）
    int bossAttackDmg = 5;   // BOSS攻击力（兼容旧代码；实时战斗里会叠加随机扰动）
    int bossCount = 1;       // BOSS数量
    int roundLimit = 20;     // 回合限制（超过则判负）
    int coinConsumption = 5; // 复活金币消耗（玩家阵亡后付费复活的花费）
    QVector<int> bArray;     // B数组：多个 BOSS 的血量列表 [hp1, hp2, ...]，按顺序挑战
    QVector<Skill> skills;   // AI玩家可用技能列表
};

// BOSS战计算结果结构体：calculateOptimalStrategy() 的求解输出
struct BossResult {
    int minRounds;               // 击败全部 BOSS 的理论最少回合数
    QVector<int> skillSequence;  // 最优技能序列（按回合顺序记录每回合所用技能的索引）
    int suggestedRounds;         // 建议限定回合数（供界面填入，约为 minRounds 的一半再+1）
    int reviveCost;              // 建议复活金币费用（此处置 0，实际由界面依据迷宫主干路资源计算）
};

// 【多BOSS分支限界】：计算依次击败所有 BOSS 的最少回合数与最优技能序列。
// 输入：
//   bossHPs —— 各 BOSS 的血量列表（按挑战顺序，击败前一个才打下一个）
//   skills  —— AI 玩家可用技能列表（含伤害与冷却）
// 输出：BossResult（最少回合数 + 达成它的技能释放序列 + 建议参数）。
// 实现要点（见 .cpp）：把"当前第几个 BOSS + 其剩余血量 + 各技能冷却状态"编码为一个整数状态，
//   在该状态空间上做 BFS（回合数即层数，天然最短），并用乐观下界剪枝加速。
BossResult calculateOptimalStrategy(const QVector<int> &bossHPs,
                                    const QVector<Skill> &skills);

#endif // BOSS_BATTLE_H
