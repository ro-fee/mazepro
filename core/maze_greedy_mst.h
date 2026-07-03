#ifndef MAZE_GREEDY_MST_H
#define MAZE_GREEDY_MST_H

#include "maze_base.h"

// 贪心(MST)迷宫生成器
// 使用随机化Kruskal最小生成树算法生成完美迷宫
// 算法思想：
//   1. 将所有单元格之间的墙壁视为边
//   2. 随机打乱边的顺序
//   3. 使用并查集依次处理每条边，如果两个单元格未连通则打通墙壁
// 结果保证：所有单元格连通且无环（树结构）
class MazeGreedyMST : public Maze
{
// 【关键数据结构】并查集(Union-Find)用于 O(近似常数) 判断两单元格是否已连通、避免成环。
// 【复杂度】边数 E≈2V，洗牌 O(E)，并查集操作近似线性，整体约 O(V)=O(n²)。
public:
    MazeGreedyMST();                                                  // 构造函数（无特殊初始化）
    void generate(int size, int coinCount, int trapCount) override;   // 生成入口：铺满墙、挖单元格后调用 Kruskal
    QString algorithmName() const override { return "贪心(MST)"; }    // 算法名称，供界面显示

private:
    void generateRandomizedKruskal();  // 随机化Kruskal算法实现：列边->洗牌->并查集选边打通
};

#endif // MAZE_GREEDY_MST_H
