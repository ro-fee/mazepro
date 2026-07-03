// ============================================================================
// mainwindow.h —— 主窗口类声明
// ----------------------------------------------------------------------------
// MainWindow 是整个应用的“外壳”，负责统筹所有功能页面：
//   - 左侧是一个导航列表（QListWidget），列出全部功能项；
//   - 右侧是一个堆叠容器（QStackedWidget），同一时刻只显示其中一页；
//   - 点击导航项或页面内的跳转按钮，都会调用 switchPage 完成翻页。
// 主窗口还负责给整个程序套用统一的深色主题样式表。
// ============================================================================

#ifndef MAINWINDOW_H         // 头文件保护，避免重复包含
#define MAINWINDOW_H

#include <QMainWindow>       // 主窗口基类（带菜单栏/状态栏/停靠区的顶层窗口）
#include <QStackedWidget>    // 堆叠控件：像一叠卡片，一次只显示一张
#include <QListWidget>       // 列表控件：用作左侧导航栏
// 以下六个头文件分别是六个功能页面的类声明，主窗口需要创建它们的实例。
#include "page_home.h"
#include "page_maze_generate.h"
#include "page_maze_compare.h"
#include "page_dp_resource.h"
#include "page_boss_battle.h"
#include "page_play_test.h"

// QT_BEGIN_NAMESPACE / QT_END_NAMESPACE 是 Qt 定义的命名空间宏，
// 用于兼容不同 Qt 命名空间配置；中间前置声明 uic 生成的 Ui::MainWindow。
QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

// 主窗口：应用的主框架
// 左侧为导航列表，右侧为堆叠页面（QStackedWidget）
// 管理6个页面的切换：首页、迷宫生成、迷宫对比、资源路径、BOSS战斗、游玩模拟
class MainWindow : public QMainWindow
{
    Q_OBJECT   // 启用信号槽等元对象特性

public:
    explicit MainWindow(QWidget *parent = nullptr);  // 构造函数，parent 一般为空（顶层窗口）
    ~MainWindow() override;                           // 析构函数，override 表明覆盖基类虚析构

private slots:
    // 槽函数：切换到第 index 页，同时同步左侧导航高亮与右侧堆叠内容。
    void switchPage(int index);  // 切换页面（同步导航列表和堆叠控件）

private:
    void setupUI();         // 初始化所有页面并建立连接
    void applyStyleSheet();  // 应用全局深色主题样式表

    Ui::MainWindow *ui;     // 指向界面对象，访问 list_nav、stacked_content 等控件

    // 六个功能页面（注释中的数字即它们在堆叠控件里的索引，也是导航行号）
    page_home *m_pageHome;                  // 0: 首页
    page_maze_generate *m_pageMazeGenerate; // 1: 迷宫生成
    page_maze_compare *m_pageMazeCompare;   // 2: 迷宫对比
    page_dp_resource *m_pageDPResource;     // 3: 资源路径(DP)
    page_boss_battle *m_pageBossBattle;     // 4: BOSS战斗
    page_play_test *m_pagePlayTest;         // 5: 游玩模拟
};

#endif // MAINWINDOW_H
