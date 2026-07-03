// ============================================================================
// 文件：maze_manager.cpp
// 作用：实现 maze_manager.h 中声明的 MazeManager 单例的成员函数，
//       重点是单例的创建、迷宫指针的存取与生命周期管理，以及“最优迷宫”的选择逻辑。
// ============================================================================
#include "maze_manager.h"

// 静态成员必须在类外单独定义一次（这里同时给出初值 nullptr）。
// 程序刚启动时还没有任何实例，所以初值为空指针。
MazeManager *MazeManager::s_instance = nullptr;

// 单例模式：全局唯一的管理器实例
// 构造函数使用“成员初始化列表”（冒号后面这一串）在进入函数体之前就给成员赋初值，
// 顺序应与成员在头文件中的声明顺序一致。
MazeManager::MazeManager(QObject *parent)
    : QObject(parent)             // 先调用基类 QObject 的构造，把 parent 传上去（用于对象树内存管理）
    , m_bestMazeIndex(-1)        // -1表示尚未选定最优迷宫
    , m_mazeGeneration(0)         // 迷宫代数计数器，用于检测重新生成
    , m_playerHP(50)              // 默认玩家生命值
    , m_playerCoins(0)            // 初始金币
    , m_playerPos(0, 0)           // 初始位置
{
    for (int i = 0; i < 4; ++i)
        m_mazeList[i] = nullptr;  // 初始化所有迷宫槽为空
                                  // （数组成员无法在初始化列表里逐个赋值，故在函数体内循环置空）
}

MazeManager* MazeManager::instance()
{
    // 懒汉式单例：首次调用时创建
    // “懒汉式”意为延迟到第一次真正需要时才创建对象；之后每次调用都复用同一个实例。
    if (!s_instance)                       // 若还没创建过
        s_instance = new MazeManager();    // 就创建唯一实例（构造函数是私有的，但本静态成员函数有权调用）
    return s_instance;                     // 返回这个全局唯一实例
}

void MazeManager::setMaze(int index, Maze *maze)
{
    // 设置指定索引的迷宫，自动释放旧迷宫
    if (index >= 0 && index < 4) {         // 先做边界检查，索引必须在 0~3 之间
        delete m_mazeList[index];          // 释放该槽位上原有的迷宫对象，防止内存泄漏
                                           // （对 nullptr 执行 delete 是安全的，什么都不会发生）
        m_mazeList[index] = maze;          // 让该槽位指向新迷宫（管理器从此接管其所有权）
        ++m_mazeGeneration;  // 递增代数，通知其他页面迷宫已更新
        emit mazeGenerated(index);         // 发射信号，通知所有关心此事件的界面：某个迷宫已生成
    }
}

Maze* MazeManager::getMaze(int index)
{
    // 按索引取出对应迷宫指针；索引合法就返回，否则返回空指针。
    if (index >= 0 && index < 4)
        return m_mazeList[index];
    return nullptr;  // 索引越界时的安全返回值
}

Maze* MazeManager::getBestMaze()
{
    // 返回选定的最优迷宫，如果未选定则返回第一个可用的
    if (m_bestMazeIndex >= 0 && m_bestMazeIndex < 4)  // 已选定且索引合法
        return m_mazeList[m_bestMazeIndex];
    // 回退：返回第一个已生成的迷宫
    // 当没有明确选定最优迷宫（索引为 -1）时，退而求其次，
    // 从头扫描，返回第一个非空的迷宫，保证调用方尽量能拿到可用数据。
    for (int i = 0; i < 4; ++i) {
        if (m_mazeList[i])
            return m_mazeList[i];
    }
    return nullptr;  // 四个槽位都为空 → 确实没有任何迷宫可返回
}
