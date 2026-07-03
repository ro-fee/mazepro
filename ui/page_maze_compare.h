// ============================================================================
// page_maze_compare.h —— 迷宫对比页面的类声明
// ----------------------------------------------------------------------------
// 该页面把四种算法生成的迷宫放在一起横向比较：
//   - 一张“对比表”列出各算法的时间/空间复杂度、分支度、路径长度；
//   - 一张“连通性表”验证每个迷宫是否无孤立区域、是否唯一通路；
//   - 四个缩略图直观展示迷宫外形，点“详情”可弹出大图；
//   - 一个下拉框让用户挑出“最优迷宫”，选定后写回 MazeManager 供后续功能使用。
// ============================================================================

#ifndef PAGE_MAZE_COMPARE_H     // 头文件保护
#define PAGE_MAZE_COMPARE_H

#include <QWidget>              // 页面基类
#include <QShowEvent>          // 显示事件类型，重写 showEvent 时需要
#include "core/maze_manager.h" // 迷宫数据管理器，取用四个迷宫都靠它

namespace Ui {
class page_maze_compare;        // 前置声明 uic 生成的界面类
}

// 迷宫对比页面
// 对四种算法生成的迷宫进行横向对比，包括时间复杂度、空间复杂度、分支度、路径长度
// 提供连通性和唯一通路验证，支持选定最优迷宫供后续使用
class page_maze_compare : public QWidget
{
    Q_OBJECT

public:
    explicit page_maze_compare(QWidget *parent = nullptr);  // 构造函数
    ~page_maze_compare();                                    // 析构函数

signals:
    void navigateTo(int pageIndex);  // 页面导航信号

private slots:
    void onDetail(int index);            // 查看迷宫详情弹窗
    void onBestMazeChanged(int index);   // 最优迷宫下拉框变更
    void onConfirm();                    // 确认选定最优迷宫
    void refreshAll();                   // 刷新所有迷宫数据

private:
    void setupUI();                  // 初始化界面（表格、缩略图等）
    void setupConnections();         // 建立信号槽连接
    void loadMazes();                // 加载并显示所有迷宫数据
    // 重写 QWidget::showEvent：每当该页面被显示出来时被 Qt 自动调用，
    // 用于在进入页面的瞬间刷新最新迷宫数据（其它页面可能刚生成/修改过迷宫）。
    void showEvent(QShowEvent *event) override;  // 页面进入时自动刷新

    Ui::page_maze_compare *ui;       // 界面对象指针
};

#endif // PAGE_MAZE_COMPARE_H
