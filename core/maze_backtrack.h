#ifndef MAZE_BACKTRACK_H
#define MAZE_BACKTRACK_H

#include "maze_base.h"

// 回溯(DFS)迷宫生成器
// 使用深度优先搜索 + 随机回溯生成完美迷宫
// 算法思想：
//   1. 从起点开始，随机选择一个未访问的相邻单元格
//   2. 打通当前格子和目标格子之间的墙壁
//   3. 递归访问目标格子
//   4. 当所有方向都访问过时回溯
// 结果保证：所有单元格连通且无环（树结构），路径有"蜿蜒"特征
//
// 【实现要点】本类不使用显式栈，而是依赖 dfs() 的递归调用（系统调用栈）完成回溯。
//            单元格位于奇数坐标、墙位于偶数坐标，每步"跳 2 格"访问相邻单元格并打通中间墙。
// 【复杂度】  时间 O(V)=O(n²)（每个单元格恰好访问一次）；递归栈空间最坏 O(V)。
// 【继承关系】继承自 Maze 基类，网格 m_grid、尺寸 m_size、起终点、金币陷阱等成员由基类提供。
class MazeBacktrack : public Maze
{
public:
    MazeBacktrack();                                                  // 构造函数（无特殊初始化）
    void generate(int size, int coinCount, int trapCount) override;   // 生成迷宫的统一入口（重写基类虚函数）
    QString algorithmName() const override { return "回溯(DFS)"; }    // 返回算法名称，供界面显示

private:
    void dfs(int row, int col);           // 深度优先搜索递归函数：从 (row,col) 递归雕刻通路并回溯
    bool inBounds(int r, int c) const;    // 检查坐标是否在内部区域（不含最外圈边界）
};

#endif // MAZE_BACKTRACK_H
