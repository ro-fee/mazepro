// ============================================================================
// page_play_test.h —— “游玩模拟”页面的类声明头文件
// ----------------------------------------------------------------------------
// 本页面把前面几步的算法成果串成一个可交互的小游戏：
//   1. 玩家从起点出发，用 WASD 键或界面按钮在迷宫中移动（movePlayer 做碰撞检测）。
//   2. 踩到金币 +50 分并把该格变回普通路径；踩到陷阱 -30 分同样变回路径。
//   3. 走到终点/BOSS 格触发 BOSS 战（弹出 BossBattleWidget 对话框，处理胜/负/复活）。
//   4. 战争迷雾：默认只显示玩家周围 3x3 及已探索区域，可临时“显示全图 3 秒”。
//   5. AI 自动模式：用树形DP预先算好最优资源路径，再用 500ms 定时器一步步自动走。
//
// 头文件保护宏，防止重复包含。
// ============================================================================
#ifndef PAGE_PLAY_TEST_H
#define PAGE_PLAY_TEST_H

#include <QWidget>                              // 基础控件类
#include <QTimer>                               // 定时器：AI自动走 & 全图显示计时
#include <QDialog>                              // 对话框：BOSS 战以模态对话框弹出
#include <QShowEvent>                           // 显示事件类型
#include "core/maze_manager.h"                  // 迷宫全局管理器
#include "core/dp_resource.h"                   // 树形DP：为AI预计算最优路径
#include "ui/widgets/boss_battle_widget.h"      // BOSS 战斗控件

namespace Ui {
class page_play_test;
}

// 游玩模拟页面：玩家手动操作或AI自动执行资源收集路径
// 使用方向键/WASD移动，收集金币避开陷阱，到达终点后进入BOSS战
class page_play_test : public QWidget
{
    Q_OBJECT

public:
    explicit page_play_test(QWidget *parent = nullptr);
    ~page_play_test();

signals:
    // 导航信号：切换到指定页面索引
    void navigateTo(int pageIndex);

private slots:
    void onMoveUp();       // 向上移动
    void onMoveDown();     // 向下移动
    void onMoveLeft();     // 向左移动
    void onMoveRight();    // 向右移动
    void onFogToggle();    // 战争迷雾开关
    void onShowAll();      // 临时显示全图3秒
    void onAIAuto();       // AI自动执行最优资源收集路径
    void onAITimerTick();  // AI定时器触发，逐步移动
    void onRestart();      // 重新开始游戏

private:
    void setupConnections();           // 建立信号槽连接
    void initGame();                   // 初始化/重置游戏状态
    void movePlayer(int dr, int dc);   // 玩家移动
    void updateGameDisplay();          // 更新界面显示
    void enterBossFight();             // 进入BOSS战
    void showBattleDialog();           // 显示BOSS战对话框
    bool isWalkable(int row, int col) const;  // 判断格子是否可通行
    void showEvent(QShowEvent *event) override;
    void hideEvent(QHideEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

    Ui::page_play_test *ui;
    QTimer *m_aiTimer;           // AI自动移动定时器
    QTimer *m_fogShowTimer;      // 全图显示临时定时器
    BossBattleWidget *m_bossWidget;  // BOSS战控件
    int m_playerRow;             // 玩家当前行
    int m_playerCol;             // 玩家当前列
    int m_playerHP;              // 玩家生命值
    int m_playerCoins;           // 玩家金币数
    int m_steps;                 // 已走步数
    int m_aiStepIdx;             // AI路径当前步骤索引
    QVector<QPoint> m_aiPath;   // AI预计算的最优路径
    Maze *m_gameMaze;            // 当前游戏迷宫
    QVector<QVector<CellType>> m_originalGrid;  // 迷宫原始格子备份（用于重置）
    int m_savedGeneration;       // 保存时的迷宫代数
};

#endif // PAGE_PLAY_TEST_H
