// ============================================================================
// 文件：maze_base.h
// 作用：定义迷宫系统的“基类”与相关基础数据结构。
//       本项目实现了 4 种迷宫生成算法（分治 / 贪心 / 回溯 / 分支限界），
//       它们全部继承自这里定义的 Maze 抽象基类，从而共享一套通用的
//       迷宫数据存储、连通性检测、最短路径计算、序列化等功能。
//
// 头文件保护（Include Guard）：
//   下面的 #ifndef / #define / #endif 组合用于防止同一个头文件被重复包含。
//   如果 MAZE_BASE_H 这个宏还没有被定义过，就定义它并编译文件内容；
//   若第二次被 #include，宏已存在，整段内容会被跳过，避免“重复定义”错误。
// ============================================================================
#ifndef MAZE_BASE_H
#define MAZE_BASE_H

// 引入 Qt 提供的容器与基础类型：
#include <QVector>    // QVector<T>：动态数组容器（类似 std::vector），用于存储迷宫矩阵、坐标列表
#include <QPoint>     // QPoint：表示一个二维整数坐标点（x,y），本项目用它保存格子的(行,列)
#include <QString>    // QString：Qt 的字符串类，支持 Unicode，用于序列化文本
#include <QStringList> // QStringList：QString 的列表，常配合 split()/join() 做字符串切分与拼接

// 迷宫格子类型枚举
// 说明：迷宫矩阵中的每个格子都是下面这些取值之一。
//       枚举底层是整型，这里显式写出 0~6 的数值，方便在序列化时直接以数字保存/读取。
enum CellType {
    Wall  = 0,  // 墙壁（不可通行）——BFS/路径搜索会跳过此类格子
    Path  = 1,  // 路径（可通行）——玩家可以走的普通通道
    Start = 2,  // 起点（玩家出生位置）
    End   = 3,  // 终点（通关位置，触发BOSS战）
    Coin  = 4,  // 金币（收集+50金币）——本质仍是可通行格子，只是额外带奖励
    Trap  = 5,  // 陷阱（踩中-30金币）——本质仍是可通行格子，只是额外带惩罚
    Boss  = 6   // BOSS（同终点，用于标记）——数值上单独区分，逻辑位置与终点相同
};

// 生成步骤记录结构体（用于回放迷宫生成过程）
// 设计意图：迷宫生成算法在运行时，每“做一步动作”（比如打通一面墙）就记录一条 Step，
//           之后 UI 可以按顺序逐帧回放这些快照，做成生成过程的动画演示。
struct Step {
    int row;                              // 步骤发生的行（本步操作的格子行号）
    int col;                              // 步骤发生的列（本步操作的格子列号）
    QString description;                  // 步骤描述文字（例如“打通(3,4)与(3,5)之间的墙”）
    QVector<QVector<CellType>> gridSnapshot;  // 该步骤时的迷宫状态快照（整张矩阵的完整拷贝）
                                              // 注意：这里保存的是“整张网格的深拷贝”，
                                              // 因此回放时每一帧都能还原当时的全貌，
                                              // 代价是内存占用较大（步骤数 × 网格大小）。
};

// 迷宫基类：定义迷宫数据结构和通用操作
// 所有迷宫生成算法（分治、贪心、回溯、分支限界）都继承此类。
// 由于含有纯虚函数（=0），Maze 是“抽象类”，不能被直接实例化，
// 只能通过其派生类（各具体算法）来创建对象。
class Maze
{
public:
    Maze();           // 构造函数：把迷宫初始化为空（尺寸为 0）
    virtual ~Maze();  // 虚析构函数：保证通过基类指针 delete 派生类对象时，
                      // 能正确调用到派生类的析构函数，避免资源泄漏

    // 纯虚函数（=0 表示此处不实现，强制子类提供实现）：
    // generate 负责真正“生成”迷宫，不同子类用不同算法填充矩阵。
    virtual void generate(int size, int coinCount, int trapCount) = 0;
    virtual QString algorithmName() const = 0;  // 返回算法中文名称（如“分治法”），用于界面显示

    // 迷宫属性检测（这些函数都是 const，表示只读取、不修改迷宫数据）
    bool isConnected() const;       // 检查起点到终点是否连通（能否从 S 走到 E）
    bool hasUniquePath() const;     // 检查迷宫是否是树结构（无环、任意两点间唯一通路）
    int  computePathLength() const; // BFS计算起点到终点的最短路径长度（步数）
    QVector<QPoint> getPath() const; // 获取起点到终点的唯一路径（注意：返回的路径不含起点和终点）
    int  countBranches() const;     // 计算平均分支度（每个非墙格子的平均可通行邻居数）

    // 序列化/反序列化：把迷宫和一个字符串互相转换，便于存盘、传输或写入 JSON。
    QString toString() const;       // 将迷宫序列化为字符串（自定义紧凑格式）
    void fromString(const QString &data);  // 从字符串恢复迷宫（与 toString 格式一一对应）

    // 属性访问器（getter）：以只读方式对外暴露内部数据。
    // 这些函数返回的是“值拷贝”（QVector 按值返回会复制内容），调用方无法直接改到内部成员。
    int size() const { return m_size; }                        // 迷宫边长
    QVector<QVector<CellType>> grid() const { return m_grid; } // 整张网格矩阵（拷贝）
    QPoint startPos() const { return m_start; }                // 起点坐标
    QPoint endPos() const { return m_end; }                    // 终点坐标
    QVector<QPoint> coins() const { return m_coins; }          // 所有金币坐标列表
    QVector<QPoint> traps() const { return m_traps; }          // 所有陷阱坐标列表
    QPoint bossPos() const { return m_end; }  // BOSS位置即终点位置（二者坐标相同）

    void setCell(int row, int col, CellType type);  // 修改指定格子的类型（带边界检查）
    QVector<Step> steps() const { return m_steps; }  // 获取生成步骤记录（供 UI 回放）

// protected（受保护）成员：只有本类和其派生类（各生成算法）能访问，
//                          对外部代码隐藏，属于迷宫的“内部实现细节”。
protected:
    int m_size;                           // 迷宫尺寸（奇数，如11、21、31）；行数=列数=m_size
    QVector<QVector<CellType>> m_grid;    // 迷宫格子矩阵，m_grid[行][列] 存该格子的类型
    QPoint m_start;                       // 起点坐标（x=行, y=列）
    QPoint m_end;                         // 终点坐标（x=行, y=列）
    QVector<QPoint> m_coins;             // 金币位置列表（放置金币后填充）
    QVector<QPoint> m_traps;             // 陷阱位置列表（放置陷阱后填充）
    QVector<Step> m_steps;               // 生成步骤记录（用于回放，由 addStep 逐步追加）

    // 供派生类调用的工具函数：
    void addStep(int row, int col, const QString &desc);  // 记录一步生成动作（含当前网格快照）
    void clearSteps();                                     // 清空所有已记录的步骤
    void placeCoinsAndTraps(int coinCount, int trapCount); // 在生成好的迷宫上随机放置金币和陷阱
    void bfsMark(const QVector<QVector<CellType>> &grid,   // BFS 洪水填充：从起点标记所有可达的非墙格子
                 QVector<QVector<bool>> &visited,           // 传入的访问标记矩阵，会被就地写入结果
                 int startRow, int startCol) const;         // BFS 的起始格子（行,列）
};

#endif // MAZE_BASE_H
