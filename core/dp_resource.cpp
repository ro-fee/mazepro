#include "dp_resource.h"
#include <QQueue>
#include <QSet>
#include <climits>

// ========== 辅助数据结构 ==========

// 四个方向的偏移量：上、下、左、右
static const int DIRS[4][2] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}};

// ========== 树形DP核心算法 ==========
// 迷宫由生成算法保证是一棵树（完美迷宫，无环），因此可以使用树形DP。
//
// 核心思路：
//   1. BFS确定每个格子的深度（距起点的距离）和父节点
//   2. 找到从起点到终点的唯一必经路径（主干道）
//   3. 从叶子向根做后序遍历DP，计算每个子树的最优价值：
//      - 对于必经路径上的子节点：必须走，其价值全部计入
//      - 对于侧枝子节点（分叉）：只有当子树最优价值 > 0 时才进入
//        （即该侧枝的收益大于代价，弊大于利则跳过）
//   4. 路径重构：沿必经路径走，在分叉点进入正收益侧枝并返回

DPResult calculateOptimalPath(Maze *maze, int coinValue, int trapValue)
{
    DPResult result;
    result.maxValue = INT_MIN;  // 先置为哨兵值，若中途返回则表示"未算出/不可达"

    // 输入合法性检查：迷宫指针为空或尺寸为 0 时直接返回空结果
    if (!maze || maze->size() == 0) return result;

    int n = maze->size();          // 迷宫边长（行数=列数）
    auto grid = maze->grid();      // 取迷宫格子矩阵的一份拷贝（值语义，后续只读）
    QPoint start = maze->startPos();  // 起点坐标
    QPoint end = maze->endPos();      // 终点坐标
    int sr = start.x(), sc = start.y();  // 起点行、列（拆成整数便于索引）
    int er = end.x(), ec = end.y();      // 终点行、列

    // ---- 第一步：BFS确定深度和父节点 ----
    // 以起点为根对迷宫（树）做一次广度优先遍历，把无向的迷宫图转成"有根树"：
    //   depth[r][c]  记录该格到起点的距离（层数），用来区分父子方向（深度大者为子节点）；
    //   parent[r][c] 记录该格在 BFS 树中的父节点，用来回溯主干道；
    //   bfsOrder     按访问先后记录所有可达格子，其【逆序】正好是"从叶子到根"的后序，供 DP 使用。
    QVector<QVector<int>> depth(n, QVector<int>(n, -1));                  // -1 表示尚未访问
    QVector<QVector<QPoint>> parent(n, QVector<QPoint>(n, QPoint(-1, -1))); // (-1,-1) 表示无父节点
    QVector<QPoint> bfsOrder;  // BFS访问顺序，后面DP遍历会用其逆序

    QQueue<QPoint> q;
    q.enqueue(start);        // 从起点开始扩散
    depth[sr][sc] = 0;       // 起点深度为 0
    bfsOrder.append(start);  // 起点是访问序列的第一个

    while (!q.isEmpty()) {
        QPoint cur = q.dequeue();       // 取出队首格子
        int r = cur.x(), c = cur.y();
        for (int d = 0; d < 4; ++d) {   // 尝试上、下、左、右四个方向
            int nr = r + DIRS[d][0];
            int nc = c + DIRS[d][1];
            // 越界检查 + 未访问检查(depth==-1) + 墙壁检查：三者都通过才是合法的子节点
            if (nr >= 0 && nr < n && nc >= 0 && nc < n
                && depth[nr][nc] == -1 && grid[nr][nc] != Wall) {
                depth[nr][nc] = depth[r][c] + 1;  // 子节点深度 = 父节点深度 + 1
                parent[nr][nc] = cur;             // 记录父节点，供主干道回溯
                bfsOrder.append(QPoint(nr, nc));  // 追加到访问序列
                q.enqueue(QPoint(nr, nc));        // 入队，稍后继续扩散
            }
        }
    }

    // 终点在 BFS 中未被访问到，说明起点与终点不连通，返回空结果
    if (depth[er][ec] == -1) return result;

    // ---- 第二步：标记必经路径（从起点到终点的唯一路径，即"主干道"）----
    // 因为迷宫是树，起点到终点的路径唯一。从终点沿 parent 指针一路回溯到起点，
    // 途经的每个格子都属于主干道，onMainPath 置 true。主干道上的格子是"必须走"的。
    QVector<QVector<bool>> onMainPath(n, QVector<bool>(n, false));
    {
        QPoint cur = end;    // 从终点开始向上回溯
        int safety = 0;      // 安全计数器：防止异常情况下 parent 成环导致死循环
        while (cur != QPoint(-1, -1) && safety < n * n) {
            ++safety;
            onMainPath[cur.x()][cur.y()] = true;  // 标记当前格为主干道
            if (cur == start) break;              // 回溯到起点即结束
            cur = parent[cur.x()][cur.y()];       // 跳到父节点，继续向根回溯
        }
    }

    // ---- 第三步：树形DP（后序遍历：从叶子到根）----
    // 状态定义：bestVal[r][c] = 以 (r,c) 为根的子树所能获得的最高净收益。
    //   含义：假设玩家从 (r,c) 的父节点走进 (r,c)，则在 (r,c) 及其整个子树里
    //         做最优探索（正收益侧枝才进）后，能拿到的最大净值。
    // 状态转移：bestVal[r][c] = 自身价值 + Σ(必经子节点的 bestVal) + Σ(正收益侧枝子节点的 bestVal)。
    QVector<QVector<int>> bestVal(n, QVector<int>(n, 0));

    // 关键点：按 bfsOrder 的【逆序】遍历，即从深度最大的节点（叶子）开始向根推进。
    // 这样处理到某个节点时，它的所有子节点（深度更大者）都已经算完，满足后序 DP 的依赖顺序。
    for (int idx = bfsOrder.size() - 1; idx >= 0; --idx) {
        QPoint p = bfsOrder[idx];
        int r = p.x(), c = p.y();

        // 计算当前格子的自身价值：
        // 金币格记 +coinValue，陷阱格记 trapValue(负数)，其余格子（含起点/终点/通路）记 0。
        int cellVal = 0;
        if (grid[r][c] == Coin) {
            cellVal = coinValue;
        } else if (grid[r][c] == Trap) {
            cellVal = trapValue;  // 陷阱为负数
        }

        bestVal[r][c] = cellVal;  // 先放入自身价值，再累加各子树贡献

        // 遍历四邻居，挑出"深度更大"的那些——它们就是当前节点在 BFS 树中的子节点
        for (int d = 0; d < 4; ++d) {
            int nr = r + DIRS[d][0];
            int nc = c + DIRS[d][1];
            if (nr < 0 || nr >= n || nc < 0 || nc >= n) continue;  // 越界跳过
            if (depth[nr][nc] <= depth[r][c]) continue;  // 深度不比自己大的不是子节点（是父节点或旁系），跳过

            if (onMainPath[nr][nc]) {
                // 情况一：子节点在主干道上——通往终点的必经之路，无论盈亏都必须走，
                // 因此其整棵子树的价值无条件计入（该子树的 bestVal 已含自身价值+正收益侧枝）。
                bestVal[r][c] += bestVal[nr][nc];
            } else {
                // 情况二：子节点是侧枝（分叉）——可选。这是 DP 的核心决策：
                // 只有子树净收益 > 0 才值得进入并返回；否则弊大于利，直接放弃。
                // 例如：侧枝有 1 金币(+50) 和 2 陷阱(-60)，bestVal = -10 ≤ 0，跳过。
                if (bestVal[nr][nc] > 0) {
                    bestVal[r][c] += bestVal[nr][nc];
                }
            }
        }
    }

    // 全局最优净收益 = 以起点为根的整棵树的 bestVal
    result.maxValue = bestVal[sr][sc];

    // 把整张 DP 价值表返回，供界面在每个格子上叠加显示其子树最优价值
    result.dpTable = bestVal;

    // ---- 第四步：路径重构 ----
    // 有了 bestVal 表后，重演一次最优行走过程，得到具体路径：
    // 沿主干道从起点走向终点，每到一个分叉点，就钻进所有"正收益"侧枝逛一圈再返回。
    QVector<QPoint> path;

    // 辅助递归函数：从 node 进入某条侧枝，深度优先地探索该子树中所有正收益节点，
    // 每探索完一个子分支都要"原路返回"到分叉点（因为迷宫是树，进出同一条路）。
    // 这里用一个只含静态函数的局部 struct 来承载递归（等价于自由函数，避免污染全局命名空间）。
    struct RecHelper {
        static void walkBranch(QPoint node, QPoint /*parentNode*/,
                               const QVector<QVector<int>> &depth,
                               const QVector<QVector<int>> &bestVal,
                               const QVector<QVector<CellType>> &grid,
                               int n, QVector<QPoint> &out) {
            // 踏入当前节点，记入路径
            out.append(node);
            int r = node.x(), c = node.y();

            // 遍历四邻居，找出深度更大的子节点
            for (int d = 0; d < 4; ++d) {
                int nr = r + DIRS[d][0];
                int nc = c + DIRS[d][1];
                if (nr < 0 || nr >= n || nc < 0 || nc >= n) continue;  // 越界跳过
                if (depth[nr][nc] <= depth[r][c]) continue;            // 非子节点跳过
                // 只进入净收益 > 0 的子树；收益 ≤ 0 的侧枝不值得走
                if (bestVal[nr][nc] <= 0) continue;

                // 递归深入该正收益子树
                walkBranch(QPoint(nr, nc), node, depth, bestVal, grid, n, out);
                // 子树探索完毕，回到当前分叉点（记录返程的这一步）
                out.append(node);
            }
        }
    };

    // 主循环：沿主干道从起点一格一格走向终点
    {
        QPoint cur = start;
        while (true) {
            // 把当前主干道节点记入路径
            path.append(cur);
            if (cur == end) break;   // 到达终点，行走结束

            int r = cur.x(), c = cur.y();

            // 在当前节点处，先把挂在这里的所有正收益侧枝都逛一遍（逛完自动返回本节点）
            for (int d = 0; d < 4; ++d) {
                int nr = r + DIRS[d][0];
                int nc = c + DIRS[d][1];
                if (nr < 0 || nr >= n || nc < 0 || nc >= n) continue;  // 越界跳过
                if (depth[nr][nc] <= depth[r][c]) continue;  // 非子节点跳过
                if (onMainPath[nr][nc]) continue;   // 主干道方向留到后面走，这里只处理侧枝
                if (bestVal[nr][nc] <= 0) continue;  // 无收益侧枝不进

                // 进入这条正收益侧枝，深度优先探索
                RecHelper::walkBranch(QPoint(nr, nc), cur,
                                      depth, bestVal, grid, n, path);
                // 侧枝探索结束，回到当前分叉点（记录返程步）
                path.append(cur);
            }

            // 侧枝都逛完后，沿主干道前进到下一个节点
            QPoint nextMain(-1, -1);
            for (int d = 0; d < 4; ++d) {
                int nr = r + DIRS[d][0];
                int nc = c + DIRS[d][1];
                if (nr < 0 || nr >= n || nc < 0 || nc >= n) continue;
                // 下一个主干道节点：既是子节点(深度更大)，又在主干道上
                if (depth[nr][nc] > depth[r][c] && onMainPath[nr][nc]) {
                    nextMain = QPoint(nr, nc);
                    break;  // 树上主干道只有唯一前进方向，找到即可
                }
            }
            if (nextMain == QPoint(-1, -1)) break;  // 理论上不会发生，防御性退出
            cur = nextMain;  // 推进到下一主干道节点
        }
    }

    result.optimalPath = path;  // 保存重构出的完整最优路径
    return result;
}
