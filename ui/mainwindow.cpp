// ============================================================================
// mainwindow.cpp —— 主窗口实现
// ----------------------------------------------------------------------------
// 主窗口做三件事：
//   1) 构造时先加载 .ui 界面，再初始化页面、套用样式；
//   2) setupUI 创建 6 个页面、塞进堆叠控件、并把所有导航信号接到 switchPage；
//   3) switchPage 统一处理翻页；applyStyleSheet 给全程序套一份 QSS 样式。
// ============================================================================

#include "mainwindow.h"       // 主窗口类声明
#include "ui_mainwindow.h"    // uic 生成的界面代码，定义 Ui::MainWindow
#include <QApplication>       // 用于 qApp（设置全局样式表时使用）

// ========== 构造与析构 ==========

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)         // 构造基类主窗口
    , ui(new Ui::MainWindow)      // 创建界面对象
{
    ui->setupUi(this);            // 按 .ui 设计构建界面（含 list_nav、stacked_content）
    setupUI();                    // 创建各页面并建立信号槽连接
    applyStyleSheet();            // 套用全局深色主题
}

MainWindow::~MainWindow()
{
    delete ui;                    // 释放界面对象；页面因父子关系随窗口自动销毁
}

// ========== 界面初始化 ==========

void MainWindow::setupUI()
{
    // 创建所有页面实例
    // 传入 this 作为父对象：这些页面归主窗口所有，主窗口销毁时它们会被自动删除。
    m_pageHome = new page_home(this);
    m_pageMazeGenerate = new page_maze_generate(this);
    m_pageMazeCompare = new page_maze_compare(this);
    m_pageDPResource = new page_dp_resource(this);
    m_pageBossBattle = new page_boss_battle(this);
    m_pagePlayTest = new page_play_test(this);

    // 将页面添加到堆叠控件中（索引对应导航顺序）
    // addWidget 的调用顺序决定了每页在堆叠控件中的索引，务必与导航行号一一对应。
    ui->stacked_content->addWidget(m_pageHome);         // 0: 首页
    ui->stacked_content->addWidget(m_pageMazeGenerate); // 1: 迷宫生成
    ui->stacked_content->addWidget(m_pageMazeCompare);  // 2: 迷宫对比
    ui->stacked_content->addWidget(m_pageDPResource);   // 3: 资源路径
    ui->stacked_content->addWidget(m_pageBossBattle);   // 4: BOSS战斗
    ui->stacked_content->addWidget(m_pagePlayTest);     // 5: 游玩模拟

    // 左侧导航列表切换页面
    // 当用户点选左侧导航项、当前行发生变化时，currentRowChanged 会带上新行号触发 switchPage。
    connect(ui->list_nav, &QListWidget::currentRowChanged,
            this, &MainWindow::switchPage);

    // 各个页面的导航信号统一连接到switchPage
    // 每个功能页面内部也可能有“返回/跳转”按钮，它们都发 navigateTo(索引) 信号，
    // 这里统一汇聚到同一个 switchPage，实现页面之间的自由跳转。
    connect(m_pageHome, &page_home::navigateTo, this, &MainWindow::switchPage);
    connect(m_pageMazeGenerate, &page_maze_generate::navigateTo, this, &MainWindow::switchPage);
    connect(m_pageMazeCompare, &page_maze_compare::navigateTo, this, &MainWindow::switchPage);
    connect(m_pageDPResource, &page_dp_resource::navigateTo, this, &MainWindow::switchPage);
    connect(m_pageBossBattle, &page_boss_battle::navigateTo, this, &MainWindow::switchPage);
    connect(m_pagePlayTest, &page_play_test::navigateTo, this, &MainWindow::switchPage);

    // 默认显示首页
    // 同时设置导航高亮和堆叠页面，保证启动时二者一致地停在首页（索引 0）。
    ui->list_nav->setCurrentRow(0);
    ui->stacked_content->setCurrentIndex(0);
}

// ========== 页面切换 ==========

void MainWindow::switchPage(int index)
{
    // 同步导航列表和堆叠控件
    // 先做边界检查：index 必须落在 [0, 页面总数) 之内，避免越界切换。
    if (index >= 0 && index < ui->stacked_content->count()) {
        // 关键点：防止信号递归。
        // setCurrentRow 会再次触发 currentRowChanged → switchPage，可能造成循环调用。
        // 因此先 blockSignals(true) 暂时屏蔽列表信号，改完当前行后再 blockSignals(false) 恢复。
        ui->list_nav->blockSignals(true);  // 阻止递归信号
        ui->list_nav->setCurrentRow(index);
        ui->list_nav->blockSignals(false);
        // 最后切换右侧堆叠控件显示对应索引的页面。
        ui->stacked_content->setCurrentIndex(index);
    }
}

// ========== 全局样式表 ==========

void MainWindow::applyStyleSheet()
{
    // 下面用 C++11 原始字符串字面量 R"( ... )" 定义一大段 QSS（Qt 样式表）。
    // 原始字符串内的换行、引号、井号等都按字面保留，无需转义，非常适合写 CSS 风格的样式。
    // 注意：此处仅在字符串外部添加说明注释，字符串内部内容原样保持，不作任何改动。
    QString style = R"(
/* ============ 全局基础 ============ */
QMainWindow {
    background: #1A1A2E;
}
QWidget {
    font-family: "Microsoft YaHei", "Segoe UI", sans-serif;
    font-size: 14px;
}

/* ============ 左侧导航栏 ============ */
QFrame#frame_nav {
    background: #16213E;
    border-right: 2px solid #0F3460;
}
QLabel#label_navTitle {
    background: #0F3460;
    color: #E8E8E8;
    font-size: 16px;
    font-weight: bold;
    padding: 15px 10px;
}
QListWidget#list_nav {
    background: #16213E;
    color: #CCCCCC;
    font-size: 14px;
    border: none;
    outline: none;
}
QListWidget#list_nav::item {
    padding: 14px 20px;
    border-bottom: 1px solid #1A3A6A;
}
QListWidget#list_nav::item:selected {
    background: #4A7ADF;
    color: white;
    border-left: 3px solid #FFD700;
}
QListWidget#list_nav::item:hover {
    background: #1F3460;
}

/* ============ 通用按钮基样式 ============ */
QPushButton {
    border-radius: 8px;
    padding: 8px 20px;
    font-weight: bold;
}

/* ============ 首页大按钮 ============ */
QPushButton#btn_mazeGenerate,
QPushButton#btn_mazeCompare,
QPushButton#btn_dpResource,
QPushButton#btn_bossBattle {
    min-width: 260px;
    min-height: 110px;
    font-size: 20px;
    font-weight: bold;
    color: white;
    border-radius: 16px;
    border: 3px solid #3A6ACF;
    background: qlineargradient(x1:0,y1:0,x2:0,y2:1, stop:0 #5B8DEF, stop:1 #4A7ADF);
    margin: 10px;
}
QPushButton#btn_mazeGenerate:hover,
QPushButton#btn_mazeCompare:hover,
QPushButton#btn_dpResource:hover,
QPushButton#btn_bossBattle:hover {
    background: qlineargradient(x1:0,y1:0,x2:0,y2:1, stop:0 #6B9DFF, stop:1 #5A8AEF);
    border-color: #5B8DEF;
}
QPushButton#btn_mazeGenerate:pressed,
QPushButton#btn_mazeCompare:pressed,
QPushButton#btn_dpResource:pressed,
QPushButton#btn_bossBattle:pressed {
    background: qlineargradient(x1:0,y1:0,x2:0,y2:1, stop:0 #3A6ACF, stop:1 #2A4AB0);
}

/* 游玩测试按钮 - 绿色 */
QPushButton#btn_playTest {
    min-width: 260px;
    min-height: 110px;
    font-size: 20px;
    font-weight: bold;
    color: white;
    border-radius: 16px;
    border: 3px solid #30A858;
    background: qlineargradient(x1:0,y1:0,x2:0,y2:1, stop:0 #50C878, stop:1 #40B868);
    margin: 10px;
}
QPushButton#btn_playTest:hover {
    background: qlineargradient(x1:0,y1:0,x2:0,y2:1, stop:0 #60D888, stop:1 #50C878);
}
QPushButton#btn_playTest:pressed {
    background: qlineargradient(x1:0,y1:0,x2:0,y2:1, stop:0 #30A858, stop:1 #208840);
}

/* 退出按钮 - 灰色 */
QPushButton#btn_exit {
    min-width: 260px;
    min-height: 110px;
    font-size: 20px;
    font-weight: bold;
    color: white;
    border-radius: 16px;
    border: 3px solid #555;
    background: qlineargradient(x1:0,y1:0,x2:0,y2:1, stop:0 #777, stop:1 #666);
    margin: 10px;
}
QPushButton#btn_exit:hover {
    background: qlineargradient(x1:0,y1:0,x2:0,y2:1, stop:0 #888, stop:1 #777);
}
QPushButton#btn_exit:pressed {
    background: qlineargradient(x1:0,y1:0,x2:0,y2:1, stop:0 #555, stop:1 #444);
}

/* ============ 返回按钮 ============ */
QPushButton#btn_back {
    min-width: 90px;
    min-height: 34px;
    background: #3A3A5C;
    color: #DDD;
    font-size: 14px;
    font-weight: bold;
    border: 1px solid #555;
    border-radius: 6px;
}
QPushButton#btn_back:hover {
    background: #4A4A7C;
    color: white;
}

/* ============ 生成迷宫按钮 (橙色) ============ */
QPushButton#btn_generate {
    min-width: 160px;
    min-height: 44px;
    background: qlineargradient(x1:0,y1:0,x2:0,y2:1, stop:0 #FF8C00, stop:1 #E67E00);
    color: white;
    font-size: 16px;
    font-weight: bold;
    border-radius: 10px;
    border: 2px solid #CC6E00;
}
QPushButton#btn_generate:hover {
    background: qlineargradient(x1:0,y1:0,x2:0,y2:1, stop:0 #FF9C20, stop:1 #F68E10);
}

/* ============ 回放按钮 ============ */
QPushButton#btn_stepFirst, QPushButton#btn_stepLast {
    min-width: 40px;
    min-height: 40px;
    background: #3A3A5C;
    color: #DDD;
    font-size: 16px;
    font-weight: bold;
    border: 1px solid #555;
    border-radius: 6px;
}
QPushButton#btn_stepFirst:hover, QPushButton#btn_stepLast:hover {
    background: #5A5A8C;
    color: white;
}
QPushButton#btn_stepPrev, QPushButton#btn_stepNext {
    min-width: 55px;
    min-height: 40px;
    background: #3A3A5C;
    color: #DDD;
    font-size: 14px;
    font-weight: bold;
    border: 1px solid #555;
    border-radius: 6px;
}
QPushButton#btn_stepPrev:hover, QPushButton#btn_stepNext:hover {
    background: #5A5A8C;
    color: white;
}

/* ============ 自动播放按钮 ============ */
QPushButton#btn_autoPlay {
    min-width: 110px;
    min-height: 40px;
    background: qlineargradient(x1:0,y1:0,x2:0,y2:1, stop:0 #50C878, stop:1 #40B868);
    color: white;
    font-size: 14px;
    font-weight: bold;
    border-radius: 8px;
    border: 1px solid #30A858;
}
QPushButton#btn_autoPlay:hover {
    background: qlineargradient(x1:0,y1:0,x2:0,y2:1, stop:0 #60D888, stop:1 #50C878);
}

/* ============ 一键生成全部 (红色) ============ */
QPushButton#btn_generateAll {
    min-width: 220px;
    min-height: 50px;
    background: qlineargradient(x1:0,y1:0,x2:0,y2:1, stop:0 #FF4444, stop:1 #E03434);
    color: white;
    font-size: 16px;
    font-weight: bold;
    border-radius: 10px;
    border: 3px solid #D02424;
}
QPushButton#btn_generateAll:hover {
    background: qlineargradient(x1:0,y1:0,x2:0,y2:1, stop:0 #FF5555, stop:1 #F04444);
}

/* ============ 表格内按钮 (查看/生成) ============ */
QPushButton[objectName^="btn_view_"] {
    min-width: 65px;
    min-height: 28px;
    background: #5B8DEF;
    color: white;
    font-size: 13px;
    font-weight: bold;
    border-radius: 5px;
    border: none;
}
QPushButton[objectName^="btn_view_"]:hover { background: #6B9DFF; }
QPushButton[objectName^="btn_gen_"] {
    min-width: 65px;
    min-height: 28px;
    background: #FF8C00;
    color: white;
    font-size: 13px;
    font-weight: bold;
    border-radius: 5px;
    border: none;
}
QPushButton[objectName^="btn_gen_"]:hover { background: #FF9C20; }

/* ============ 详情按钮 ============ */
QPushButton[objectName^="btn_detail_"] {
    min-width: 90px;
    min-height: 34px;
    background: #5B8DEF;
    color: white;
    font-size: 14px;
    font-weight: bold;
    border-radius: 8px;
    border: none;
}
QPushButton[objectName^="btn_detail_"]:hover { background: #6B9DFF; }

/* ============ 选定按钮 (绿色) ============ */
QPushButton#btn_confirm {
    min-width: 140px;
    min-height: 50px;
    background: qlineargradient(x1:0,y1:0,x2:0,y2:1, stop:0 #50C878, stop:1 #40B868);
    color: white;
    font-size: 18px;
    font-weight: bold;
    border-radius: 12px;
    border: 3px solid #30A858;
}
QPushButton#btn_confirm:hover {
    background: qlineargradient(x1:0,y1:0,x2:0,y2:1, stop:0 #60D888, stop:1 #50C878);
}

/* ============ DP按钮 ============ */
QPushButton#btn_runDP {
    min-width: 170px;
    min-height: 40px;
    background: qlineargradient(x1:0,y1:0,x2:0,y2:1, stop:0 #5B8DEF, stop:1 #4A7ADF);
    color: white;
    font-size: 15px;
    font-weight: bold;
    border-radius: 10px;
    border: 2px solid #3A6ACF;
}
QPushButton#btn_runDP:hover {
    background: qlineargradient(x1:0,y1:0,x2:0,y2:1, stop:0 #6B9DFF, stop:1 #5A8AEF);
}
QPushButton#btn_stepDP {
    min-width: 110px;
    min-height: 40px;
    background: #3A3A5C;
    color: #DDD;
    font-size: 14px;
    font-weight: bold;
    border: 1px solid #555;
    border-radius: 8px;
}
QPushButton#btn_stepDP:hover { background: #5A5A8C; color: white; }
QPushButton#btn_autoDP {
    min-width: 110px;
    min-height: 40px;
    background: qlineargradient(x1:0,y1:0,x2:0,y2:1, stop:0 #50C878, stop:1 #40B868);
    color: white;
    font-size: 14px;
    font-weight: bold;
    border-radius: 8px;
    border: 1px solid #30A858;
}
QPushButton#btn_autoDP:hover {
    background: qlineargradient(x1:0,y1:0,x2:0,y2:1, stop:0 #60D888, stop:1 #50C878);
}

/* ============ BOSS页面按钮 ============ */
QPushButton#btn_calculate {
    min-width: 260px;
    min-height: 55px;
    background: qlineargradient(x1:0,y1:0,x2:0,y2:1, stop:0 #FF4444, stop:1 #E03434);
    color: white;
    font-size: 18px;
    font-weight: bold;
    border-radius: 12px;
    border: 3px solid #D02424;
}
QPushButton#btn_calculate:hover {
    background: qlineargradient(x1:0,y1:0,x2:0,y2:1, stop:0 #FF5555, stop:1 #F04444);
}
QPushButton#btn_addSkill {
    min-width: 80px;
    min-height: 34px;
    background: #50C878;
    color: white;
    font-size: 14px;
    font-weight: bold;
    border-radius: 8px;
    border: none;
}
QPushButton#btn_addSkill:hover { background: #60D888; }
QPushButton#btn_deleteSkill {
    min-width: 80px;
    min-height: 34px;
    background: #FF6666;
    color: white;
    font-size: 14px;
    font-weight: bold;
    border-radius: 8px;
    border: none;
}
QPushButton#btn_deleteSkill:hover { background: #FF7777; }

/* ============ 游玩测试 - 方向键 ============ */
QPushButton#btn_moveUp, QPushButton#btn_moveDown,
QPushButton#btn_moveLeft, QPushButton#btn_moveRight {
    min-width: 55px;
    min-height: 55px;
    background: #5B8DEF;
    color: white;
    font-size: 24px;
    font-weight: bold;
    border-radius: 10px;
    border: 2px solid #4A7ADF;
}
QPushButton#btn_moveUp:hover, QPushButton#btn_moveDown:hover,
QPushButton#btn_moveLeft:hover, QPushButton#btn_moveRight:hover {
    background: #6B9DFF;
}

/* 战争迷雾 / 显示全图 */
QPushButton#btn_fogToggle, QPushButton#btn_showAll {
    min-width: 140px;
    min-height: 40px;
    background: #3A3A5C;
    color: #DDD;
    font-size: 14px;
    font-weight: bold;
    border: 1px solid #555;
    border-radius: 8px;
}
QPushButton#btn_fogToggle:hover, QPushButton#btn_showAll:hover {
    background: #5A5A8C;
    color: white;
}
QPushButton#btn_fogToggle:checked {
    background: #5B8DEF;
    color: white;
    border: 1px solid #4A7ADF;
}

/* AI自动走 - 紫色 */
QPushButton#btn_aiAuto {
    min-width: 140px;
    min-height: 44px;
    background: qlineargradient(x1:0,y1:0,x2:0,y2:1, stop:0 #9B59B6, stop:1 #8E44AD);
    color: white;
    font-size: 14px;
    font-weight: bold;
    border-radius: 10px;
    border: 2px solid #7D3C98;
}
QPushButton#btn_aiAuto:hover {
    background: qlineargradient(x1:0,y1:0,x2:0,y2:1, stop:0 #AB69C6, stop:1 #9E54BD);
}

/* ============ 复制/导出按钮 ============ */
QPushButton#btn_copyPath {
    min-width: 120px;
    min-height: 38px;
    background: #3A3A5C;
    color: #DDD;
    font-size: 13px;
    font-weight: bold;
    border: 1px solid #555;
    border-radius: 8px;
}
QPushButton#btn_copyPath:hover { background: #5A5A8C; color: white; }
QPushButton#btn_exportAnswer, QPushButton#btn_exportBoss {
    min-width: 120px;
    min-height: 38px;
    background: #FF8C00;
    color: white;
    font-size: 13px;
    font-weight: bold;
    border-radius: 8px;
    border: 1px solid #CC6E00;
}
QPushButton#btn_exportAnswer:hover, QPushButton#btn_exportBoss:hover {
    background: #FF9C20;
}

/* 批量测试 */
QPushButton#btn_batchTest {
    min-width: 180px;
    min-height: 44px;
    background: qlineargradient(x1:0,y1:0,x2:0,y2:1, stop:0 #5B8DEF, stop:1 #4A7ADF);
    color: white;
    font-size: 15px;
    font-weight: bold;
    border-radius: 10px;
    border: 2px solid #3A6ACF;
}
QPushButton#btn_batchTest:hover {
    background: qlineargradient(x1:0,y1:0,x2:0,y2:1, stop:0 #6B9DFF, stop:1 #5A8AEF);
}

/* 更换迷宫 */
QPushButton#btn_changeMaze {
    min-width: 110px;
    min-height: 34px;
    background: #3A3A5C;
    color: #DDD;
    font-size: 13px;
    font-weight: bold;
    border: 1px solid #555;
    border-radius: 8px;
}
QPushButton#btn_changeMaze:hover { background: #5A5A8C; color: white; }

/* DP回放按钮 */
QPushButton#btn_dpStepFirst, QPushButton#btn_dpStepLast {
    min-width: 40px;
    min-height: 40px;
    background: #3A3A5C;
    color: #DDD;
    font-size: 16px;
    font-weight: bold;
    border: 1px solid #555;
    border-radius: 6px;
}
QPushButton#btn_dpStepFirst:hover, QPushButton#btn_dpStepLast:hover {
    background: #5A5A8C;
    color: white;
}
QPushButton#btn_dpStepPrev, QPushButton#btn_dpStepNext {
    min-width: 55px;
    min-height: 40px;
    background: #3A3A5C;
    color: #DDD;
    font-size: 14px;
    font-weight: bold;
    border: 1px solid #555;
    border-radius: 6px;
}
QPushButton#btn_dpStepPrev:hover, QPushButton#btn_dpStepNext:hover {
    background: #5A5A8C;
    color: white;
}

/* ============ 组框 ============ */
QGroupBox {
    font-weight: bold;
    font-size: 15px;
    color: #333;
    border: 2px solid #BBB;
    border-radius: 10px;
    margin-top: 12px;
    padding: 20px 10px 10px 10px;
    background: white;
}
QGroupBox::title {
    subcontrol-origin: margin;
    left: 15px;
    padding: 0 8px;
    color: #333;
}

/* ============ 表格 ============ */
QTableWidget {
    gridline-color: #CCC;
    background: white;
    alternate-background-color: #F0F4FF;
    border: 1px solid #BBB;
    border-radius: 6px;
    font-size: 13px;
}
QTableWidget::item:selected {
    background: #5B8DEF;
    color: white;
}
QHeaderView::section {
    background: #3A3A5C;
    color: white;
    font-weight: bold;
    padding: 6px;
    border: 1px solid #555;
    font-size: 13px;
}

/* ============ 标签 ============ */
QLabel {
    color: #222;
}

/* ============ SpinBox ============ */
QSpinBox {
    border: 2px solid #BBB;
    border-radius: 6px;
    padding: 4px 8px;
    font-size: 14px;
    background: white;
    min-height: 28px;
}
QSpinBox:focus {
    border-color: #5B8DEF;
}

/* ============ 文本框 ============ */
QTextEdit {
    border: 2px solid #BBB;
    border-radius: 8px;
    padding: 6px;
    background: #FAFAFA;
    font-size: 13px;
}
QLineEdit {
    border: 2px solid #BBB;
    border-radius: 6px;
    padding: 4px 8px;
    font-size: 14px;
    background: white;
    min-height: 28px;
}

/* ============ 下拉框 ============ */
QComboBox {
    border: 2px solid #BBB;
    border-radius: 6px;
    padding: 4px 10px;
    font-size: 14px;
    background: white;
    min-height: 30px;
}
QComboBox:hover { border-color: #5B8DEF; }
QComboBox::drop-down {
    border: none;
    background: #3A3A5C;
    border-radius: 0 4px 4px 0;
    width: 24px;
}

/* ============ 滑动条 ============ */
QSlider::groove:horizontal {
    border: 1px solid #BBB;
    height: 8px;
    background: #DDD;
    border-radius: 4px;
}
QSlider::handle:horizontal {
    background: #5B8DEF;
    border: 2px solid #3A6ACF;
    width: 18px;
    height: 18px;
    margin: -6px 0;
    border-radius: 9px;
}
QSlider::handle:horizontal:hover {
    background: #6B9DFF;
}

/* ============ 进度条 ============ */
QProgressBar {
    border: 2px solid #BBB;
    border-radius: 8px;
    text-align: center;
    font-weight: bold;
    background: #EEE;
    height: 22px;
}
QProgressBar::chunk {
    background: qlineargradient(x1:0,y1:0,x2:0,y2:1, stop:0 #5B8DEF, stop:1 #4A7ADF);
    border-radius: 6px;
}

/* ============ 滚动区域 ============ */
QScrollArea {
    border: none;
    background: transparent;
}

/* ============ 树控件 ============ */
QTreeWidget {
    border: 2px solid #BBB;
    border-radius: 8px;
    background: white;
    font-size: 13px;
}
QTreeWidget::item:selected {
    background: #5B8DEF;
    color: white;
}

/* ============ 单选框 ============ */
QRadioButton {
    spacing: 8px;
    font-size: 14px;
    color: #333;
}
QRadioButton::indicator {
    width: 18px;
    height: 18px;
}
QRadioButton::indicator:checked {
    background: #5B8DEF;
    border: 2px solid #3A6ACF;
    border-radius: 9px;
}

/* ============ 页面背景 ============ */
QStackedWidget#stacked_content {
    background: #F0F2F5;
}
)";

    // 把上面拼好的样式表字符串应用到整个应用程序（qApp）。
    // 使用 qApp->setStyleSheet 是全局生效：所有窗口、所有控件都会按此 QSS 渲染，
    // 而不是仅作用于当前窗口，因而各功能页面外观风格得以统一。
    qApp->setStyleSheet(style);
}
