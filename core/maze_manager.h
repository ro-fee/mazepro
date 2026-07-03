// ============================================================================
// 文件：maze_manager.h
// 作用：声明 MazeManager 这个“全局单例管理器”。
//       它像一个中央数据仓库，被程序的各个界面（页面）共享访问，用来保存：
//         - 4 种算法各自生成的迷宫对象
//         - 当前选定的“最优迷宫”是哪一个
//         - 动态规划(DP)资源收集的计算结果缓存
//         - BOSS 战的配置与计算结果缓存
//         - 玩家的跨页面状态（生命值 HP、金币、当前位置）
//       通过“信号(signal)”机制在数据变化时通知界面刷新（Qt 的信号槽机制）。
// ============================================================================
#ifndef MAZE_MANAGER_H
#define MAZE_MANAGER_H

#include <QObject>          // QObject：Qt 对象基类，提供信号槽、对象树等能力；本类要发信号故需继承它
#include "maze_base.h"      // Maze 类的定义（本管理器要持有 Maze 指针）
#include "dp_resource.h"    // DPResult 类型（动态规划资源收集的结果结构）
#include "boss_battle.h"    // BossConfig / BossResult 类型（BOSS 战相关结构）

// 迷宫管理器：全局单例，管理所有迷宫数据和游戏状态
// 负责迷宫存储、最优迷宫选择、DP结果缓存、BOSS配置等
class MazeManager : public QObject
{
    Q_OBJECT  // Qt 宏：凡是要用信号槽的类都必须写它，moc 工具据此生成元对象代码

public:
    static MazeManager* instance();  // 单例访问：全局唯一入口，返回那个唯一实例的指针

    // 迷宫代数计数器（每次生成新迷宫时递增，用于检测数据更新）
    // 界面可以记住上次看到的代数，与当前值比较即可判断“迷宫是否被重新生成过”。
    int mazeGeneration() const { return m_mazeGeneration; }

    // 迷宫存取
    void setMaze(int index, Maze *maze);  // 设置指定索引的迷宫（会接管指针所有权并释放旧对象）
    Maze* getMaze(int index);             // 获取指定索引的迷宫（越界返回 nullptr）
    Maze* getBestMaze();                  // 获取最优迷宫（未选定时回退到第一个可用迷宫）

    // 最优迷宫选择
    // 下面这类写在类内部、函数体直接跟在声明后的函数是“内联函数”，通常用于简单的读写访问。
    void setBestMazeIndex(int index) { m_bestMazeIndex = index; }  // 设定最优迷宫索引
    int bestMazeIndex() const { return m_bestMazeIndex; }         // 读取最优迷宫索引

    // DP计算结果缓存（把耗时的动态规划结果存下来，避免界面反复重算）
    void setDPResult(const DPResult &result) { m_dpResult = result; }  // 写入缓存（按引用入参避免拷贝）
    DPResult getDPResult() const { return m_dpResult; }                // 读取缓存（返回值拷贝）

    // BOSS配置和计算结果缓存
    void setBossConfig(const BossConfig &config) { m_bossConfig = config; }  // 写入 BOSS 配置
    BossConfig getBossConfig() const { return m_bossConfig; }                // 读取 BOSS 配置

    void setBossResult(const BossResult &result) { m_bossResult = result; }  // 写入 BOSS 计算结果
    BossResult getBossResult() const { return m_bossResult; }                // 读取 BOSS 计算结果

    // 玩家状态（跨页面共享）——把玩家数据集中放这里，各页面都能读写同一份
    int playerHP() const { return m_playerHP; }          // 读取生命值
    void setPlayerHP(int hp) { m_playerHP = hp; }        // 设置生命值

    int playerCoins() const { return m_playerCoins; }    // 读取金币数
    void setPlayerCoins(int coins) { m_playerCoins = coins; }  // 设置金币数

    QPoint playerPos() const { return m_playerPos; }         // 读取玩家当前位置
    void setPlayerPos(const QPoint &pos) { m_playerPos = pos; }  // 设置玩家当前位置

signals:
    // signals 区块声明“信号”：它们没有函数体，由 Qt 生成实现。
    // 当某处 emit（发射）这些信号时，所有连接(connect)到它们的槽函数会被自动调用，
    // 从而实现“数据变了 → 界面自动刷新”的解耦。
    void mazeGenerated(int index);    // 迷宫生成完成信号（携带被生成迷宫的索引）
    void bestMazeChanged(int index);  // 最优迷宫变更信号
    void dpCompleted();               // DP计算完成信号
    void bossCalculated();            // BOSS策略计算完成信号

private:
    // 构造函数设为私有 → 外部无法随意 new，只能通过 instance() 获取，这是“单例模式”的关键。
    explicit MazeManager(QObject *parent = nullptr);  // 私有构造（单例模式）；explicit 禁止隐式转换
    static MazeManager *s_instance;                    // 单例实例指针（静态，全类共享一份）

    Maze *m_mazeList[4];       // 四种算法的迷宫（索引：0=分治,1=贪心,2=回溯,3=分支限界）
                               // 存的是指针，nullptr 表示对应算法的迷宫尚未生成
    int m_bestMazeIndex;       // 选定的最优迷宫索引（-1表示未选定）
    int m_mazeGeneration;      // 迷宫代数计数器
    DPResult m_dpResult;       // DP计算结果缓存
    BossConfig m_bossConfig;   // BOSS配置缓存
    BossResult m_bossResult;   // BOSS计算结果缓存
    int m_playerHP;            // 玩家生命值
    int m_playerCoins;         // 玩家金币数
    QPoint m_playerPos;        // 玩家位置
};

#endif // MAZE_MANAGER_H
