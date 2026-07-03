// ============================================================================
// page_maze_generate.h —— 迷宫生成页面的类声明
// ----------------------------------------------------------------------------
// 该页面让用户用四种不同算法生成迷宫，并观看生成过程的“分步回放”：
//   - 顶部用一组互斥单选按钮（QButtonGroup）选择算法；
//   - 中间一张表格列出四种算法各自的迷宫，每行带“查看/生成”按钮；
//   - 生成时算法会记录每一步（steps），可用首/上/下/末按钮或滑块逐帧查看，
//     也可点“自动播放”，由一个 500ms 的 QTimer 自动向后推进帧。
// ============================================================================

#ifndef PAGE_MAZE_GENERATE_H     // 头文件保护
#define PAGE_MAZE_GENERATE_H

#include <QWidget>               // 页面基类
#include <QTimer>                // 定时器，用于自动播放回放
#include <QButtonGroup>          // 按钮组，用于算法单选的互斥管理
#include <QPushButton>           // 按钮控件（表格内的查看/生成按钮）
#include "core/maze_base.h"      // 迷宫基类 Maze（多态基类）
#include "core/maze_divide_conquer.h" // 分治法生成器
#include "core/maze_greedy_mst.h"     // 贪心最小生成树生成器
#include "core/maze_backtrack.h"      // 回溯(DFS)生成器
#include "core/maze_branch_bound.h"   // 分支限界(BFS)生成器
#include "core/maze_manager.h"        // 全局迷宫管理器

namespace Ui {
class page_maze_generate;        // 前置声明界面类
}

// 迷宫生成页面
// 支持四种算法（分治法、贪心MST、回溯DFS、分支限界BFS）的迷宫生成
// 提供生成过程回放和迷宫导出功能
class page_maze_generate : public QWidget
{
    Q_OBJECT

public:
    explicit page_maze_generate(QWidget *parent = nullptr);
    ~page_maze_generate();

signals:
    void navigateTo(int pageIndex);  // 页面导航信号

private slots:
    void onGenerate();               // 生成单个迷宫（当前选中的算法）
    void onGenerateAll();            // 一键生成全部四种迷宫
    void onViewMaze(int index);      // 查看指定算法的迷宫
    void onGenMaze(int index);       // 重新生成指定算法的迷宫
    void onStepFirst();              // 回放：跳到第一步
    void onStepPrev();               // 回放：上一帧
    void onStepNext();               // 回放：下一帧
    void onStepLast();               // 回放：跳到最后一帧
    void onAutoPlay();               // 自动播放生成过程
    void onSliderChanged(int value);  // 进度条拖拽
    void onTimerTick();              // 自动播放定时器

private:
    void setupUI();                  // 初始化界面（表格、按钮组等）
    void setupConnections();         // 建立信号槽连接
    void updateTableRow(int index, Maze *maze);  // 更新迷宫列表表格行
    void updateMazeDisplay();        // 更新迷宫显示
    int selectedAlgorithm() const;   // 获取当前选中的算法索引
    Maze* createMaze(int algoIndex); // 根据算法索引创建并生成迷宫
    // 重写 QWidget::hideEvent：页面被隐藏（切走）时 Qt 自动调用，
    // 用来停掉自动播放定时器，避免离开页面后定时器仍在后台空跑。
    void hideEvent(QHideEvent *event) override;  // 页面隐藏时停止定时器

    Ui::page_maze_generate *ui;           // 界面对象指针
    QButtonGroup *m_algoGroup;            // 算法选择按钮组（互斥）
    QTimer *m_playTimer;                  // 回放定时器
    int m_currentStep;                    // 当前回放步骤（-1表示最终状态）
    int m_currentViewMaze;               // 当前查看的迷宫算法索引
    QVector<QPushButton*> m_viewButtons; // "查看"按钮列表
    QVector<QPushButton*> m_genButtons;  // "生成"按钮列表
};

#endif // PAGE_MAZE_GENERATE_H
