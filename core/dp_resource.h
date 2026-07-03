#ifndef DP_RESOURCE_H
#define DP_RESOURCE_H

#include "maze_base.h"
#include <QVector>
#include <QPoint>
#include <climits>

// 动态规划结果结构体
// 用于封装 calculateOptimalPath() 的三项计算结果，供界面展示与游玩 AI 使用。
// optimalPath: 最优资源收集路径（包含起点和终点，界面显示时需去掉首尾两个节点）
// maxValue:    该迷宫能获得的最多资源净收益（金币收益减去陷阱损失）
// dpTable:     每个非墙壁格子的最优子树价值（用于在迷宫上叠加显示每格的 dp 值）
struct DPResult {
    // 最大资源净收益；初值 INT_MIN 作为"尚未计算/终点不可达"的哨兵标记
    int maxValue = INT_MIN;
    // 最优资源收集路径：从起点出发、探索所有正收益侧枝、最终到达终点的完整行走序列
    // （在分叉点进入侧枝后会原路返回，因此同一格可能在序列中出现多次）
    QVector<QPoint> optimalPath;
    // DP 价值表：dpTable[r][c] 表示"以 (r,c) 为根的子树"所能获得的最优净收益
    // （即从父节点进入 (r,c) 后，在其子树中做最优探索能拿到的最大净值）
    QVector<QVector<int>> dpTable;
};

// 使用【树形动态规划】计算迷宫中的最优资源收集路径。
// 输入：
//   maze      —— 迷宫对象（生成算法保证它是一棵树 / 完美迷宫，无环）
//   coinValue —— 单个金币的价值（正数，如 +50）
//   trapValue —— 单个陷阱的价值（负数，如 -30）
// 输出（DPResult）：
//   (1) 该迷宫所能得到的最多资源净收益 maxValue；
//   (2) 对应的最优资源收集路径 optimalPath；
//   (3) 每格子树最优价值表 dpTable。
//
// 算法核心思想（为什么能用树形 DP，而不是经典网格 DP）：
//   - 迷宫是一棵树（无环）：任意两点间路径唯一，故起点到终点存在唯一"必经之路"（主干道）；
//   - 主干道必须走完才能到终点，因此其上所有格子的价值无条件计入；
//   - 从主干道分叉出去的"侧枝"是可选的：进去后必须原路返回，是否值得取决于侧枝净收益；
//   - 决策准则：只有当某侧枝子树的净收益 > 0 时才进入，否则跳过（弊大于利则不取）；
//   - 例如：某侧枝含 1 个金币(+50) 和 2 个陷阱(-60)，子树净收益 = -10 ≤ 0，应跳过。
//   - 具体实现：先 BFS 建树（求深度与父节点）→ 标记主干道 → 按 BFS 逆序做后序遍历 DP →
//     从起点沿主干道重构路径，在分叉处递归探索正收益侧枝。
DPResult calculateOptimalPath(Maze *maze, int coinValue, int trapValue);

#endif // DP_RESOURCE_H
