// ============================================================================
// page_dp_resource.h —— “动态规划资源收集”页面的类声明头文件
// ----------------------------------------------------------------------------
// 本页面的功能概述：
//   1. 在选定的迷宫上运行“树形动态规划(Tree DP)”，计算一条从起点到终点、
//      能够收集到最大资源价值（金币加分、陷阱扣分）的最优路径。
//   2. 把计算得到的 DP 价值表(dpTable)填充到界面的表格控件中，供教学观察。
//   3. 提供“单步 / 上一步 / 下一步 / 首步 / 末步 / 自动播放”等演示控制，
//      用一个 300ms 的定时器沿最优路径逐格高亮，方便讲解算法过程。
//   4. 支持把路径复制到剪贴板，以及把完整计算结果导出为 dp_result.json。
//
// 说明：这里使用的 #ifndef/#define/#endif 是“头文件保护宏(include guard)”，
// 作用是防止同一个头文件在一次编译中被重复包含而导致重复定义错误。
// ============================================================================
#ifndef PAGE_DP_RESOURCE_H          // 如果尚未定义过 PAGE_DP_RESOURCE_H 这个宏
#define PAGE_DP_RESOURCE_H          // 就定义它，标记本头文件“已经被包含过一次”

#include <QWidget>                  // Qt 基础控件类 QWidget，本页面继承自它
#include <QTimer>                   // 定时器类 QTimer，用于自动播放演示
#include <QShowEvent>               // 窗口“显示事件”类，重写 showEvent 时需要
#include "core/dp_resource.h"       // 树形DP算法接口：calculateOptimalPath / DPResult
#include "core/maze_manager.h"      // 迷宫全局管理器：获取迷宫、代数、保存结果等

// Qt 的 .ui 界面文件在编译时会自动生成一个 Ui::page_dp_resource 类，
// 这里只做“前置声明”，告诉编译器有这么个类型存在，具体定义在生成的头文件里。
namespace Ui {
class page_dp_resource;
}

// page_dp_resource：动态规划资源收集页面控件，继承自 QWidget。
class page_dp_resource : public QWidget
{
    Q_OBJECT                        // Qt 元对象宏：启用信号槽、属性等机制，必须写在类体最前

public:
    // 构造函数：parent 为父控件指针，默认 nullptr（无父控件）。
    // explicit 禁止隐式类型转换，避免把一个 QWidget* 意外当作本页面对象。
    explicit page_dp_resource(QWidget *parent = nullptr);
    ~page_dp_resource();            // 析构函数：释放界面 ui 等资源

signals:
    // 导航信号：请求主窗口切换到指定索引的页面（0 通常代表首页）。
    void navigateTo(int pageIndex);

private slots:                      // 以下是响应界面操作的“槽函数”
    void onRunDP();                 // 点击“运行动态规划”：执行DP并展示结果
    void onStepDP();                // 单步演示（到末尾则循环回起点）
    void onAutoDP();                // 切换“自动演示/暂停”
    void onDPStepFirst();           // 跳到路径第一步
    void onDPStepPrev();            // 跳到上一步
    void onDPStepNext();            // 跳到下一步
    void onDPStepLast();            // 跳到最后一步
    void onTimerTick();             // 自动播放定时器每次触发时前进一格
    void onCopyPath();              // 复制最优路径文本到剪贴板
    void onExportAnswer();          // 导出结果到 dp_result.json

private:
    void setupConnections();        // 集中建立所有按钮/定时器的信号槽连接
    void refresh();                 // 页面刷新：加载迷宫并清空上一次的显示
    void displayResult();           // 把 m_currentResult 的数据渲染到界面上
    void updateDisplay(int step);   // 演示到第 step 步时更新高亮与信息
    void showEvent(QShowEvent *event) override;  // 重写：页面每次显示时自动刷新

    Ui::page_dp_resource *ui;       // 指向由 .ui 文件生成的界面对象（所有控件都挂在它下面）
    QTimer *m_dpTimer;              // 自动演示定时器（间隔 300ms）
    DPResult m_currentResult;       // 最近一次 DP 计算的完整结果（含最大值、路径、DP表）
    int m_dpStep;                   // 当前演示进行到路径的第几步（-1 表示尚未计算）
    int m_dpViewMaze;               // 当前正在查看/计算的迷宫索引（0~3，-1 表示未选定）
    QVector<QVector<CellType>> m_originalGrid;  // 迷宫原始格子的备份，用于清除上次留下的DP标记
    int m_savedGeneration;          // 备份 m_originalGrid 时对应的迷宫“代数”，用于判断迷宫是否被重新生成
};

#endif // PAGE_DP_RESOURCE_H        // 结束头文件保护宏对应的 #ifndef
