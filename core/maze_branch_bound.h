#ifndef MAZE_BRANCH_BOUND_H
#define MAZE_BRANCH_BOUND_H

#include "maze_base.h"

// 分支限界(BFS)迷宫生成器
// 使用随机化生长树算法（类似Prim算法的BFS变体）生成完美迷宫
// 算法思想：
//   1. 维护一个"前沿"集合（已访问但可能有未访问邻居的格子）
//   2. 每次随机选择一个前沿格子
//   3. 随机选择一个该格子的未访问邻居，打通墙壁
//   4. 将新格子加入前沿，如果当前格子没有更多未访问邻居则移出
// 结果保证：所有单元格连通且无环（树结构），路径较为均匀
class MazeBranchBound : public Maze
{
// 【实现要点】前沿用 QVector 保存，每轮"随机"取一个格子扩展（故非严格 BFS，而是生长树/Prim 风格）。
// 【复杂度】时间约 O(V)=O(n²)，前沿空间最坏 O(V)。
public:
    MazeBranchBound();                                                    // 构造函数（无特殊初始化）
    void generate(int size, int coinCount, int trapCount) override;       // 生成入口：铺满墙后调用 bfsGenerate
    QString algorithmName() const override { return "分支限界(BFS)"; }    // 算法名称，供界面显示

private:
    void bfsGenerate();                                  // 生长树生成主体：维护前沿、随机扩展并打通墙
    QVector<QPoint> getNeighbors(int row, int col) const; // 获取"跳 2 格"的相邻单元格（已随机顺序、已过滤越界）
};

#endif // MAZE_BRANCH_BOUND_H
