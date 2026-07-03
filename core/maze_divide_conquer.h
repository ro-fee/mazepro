#ifndef MAZE_DIVIDE_CONQUER_H
#define MAZE_DIVIDE_CONQUER_H

#include "maze_base.h"

// 分治法迷宫生成器
// 使用递归划分策略生成完美迷宫
// 算法思想：
//   1. 在矩形区域内随机建一道水平或垂直墙
//   2. 在墙上随机开一个通道
//   3. 递归处理划分出的两个子区域
//   4. 优先在较长方向上建墙，避免过于狭长的区域
// 结果保证：所有单元格连通且无环（树结构），路径具有"递归嵌套"特征
class MazeDivideConquer : public Maze
{
public:
    MazeDivideConquer();                                              // 构造函数（无特殊初始化）
    void generate(int size, int coinCount, int trapCount) override;   // 生成入口：初始化空房间后调用 divide
    QString algorithmName() const override { return "分治法"; }       // 算法名称，供界面显示

private:
    // 递归划分：在矩形[r1,c1]到[r2,c2]内建一道墙+留一个门，再对两个子矩形递归
    void divide(int r1, int c1, int r2, int c2);
    bool isValidDivide(int r1, int c1, int r2, int c2);  // 检查是否可继续划分（当前恒为 true，预留扩展）
};

#endif // MAZE_DIVIDE_CONQUER_H
