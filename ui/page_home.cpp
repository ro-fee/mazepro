// ============================================================================
// page_home.cpp —— 首页页面的实现
// ----------------------------------------------------------------------------
// 首页只有一件核心工作：把界面上的每个大按钮和对应的“跳转动作”绑定起来。
// 用户点哪个按钮，就 emit 一个带目标页索引的 navigateTo 信号，主窗口收到后翻页。
// ============================================================================

#include "page_home.h"        // 本页面类的声明
#include "ui_page_home.h"     // 由 page_home.ui 自动生成的界面代码，定义 Ui::page_home
#include <QApplication>       // 引入 qApp 宏与 QApplication::quit（退出按钮要用）

// 构造函数：使用成员初始化列表完成基类构造与 ui 对象创建。
page_home::page_home(QWidget *parent)
    : QWidget(parent)             // 先构造基类 QWidget，把父对象传上去
    , ui(new Ui::page_home)       // 在堆上创建 UI 对象，稍后由 setupUi 填充控件
{
    ui->setupUi(this);            // 把 .ui 中设计好的控件真正创建并布局到 this 上
    setupConnections();           // 建立按钮的信号槽连接
}

// 析构函数：释放 UI 对象。界面上的子控件由 Qt 对象树自动回收，这里只需删 ui。
page_home::~page_home()
{
    delete ui;
}

// 建立所有按钮的点击连接。
// 每个 connect 把某个按钮的 clicked 信号连到一个 lambda 槽，
// lambda 内部 emit navigateTo(目标索引)，从而请求主窗口切换页面。
void page_home::setupConnections()
{
    // 点击“迷宫生成”按钮 → 请求跳转到索引 1（迷宫生成页）。
    // [this] 捕获当前对象指针，使 lambda 内部能调用 emit（信号属于 this）。
    connect(ui->btn_mazeGenerate, &QPushButton::clicked, this, [this]() { emit navigateTo(1); });
    // 点击“迷宫对比”按钮 → 跳转到索引 2（迷宫对比页）。
    connect(ui->btn_mazeCompare, &QPushButton::clicked, this, [this]() { emit navigateTo(2); });
    // 点击“资源路径(DP)”按钮 → 跳转到索引 3。
    connect(ui->btn_dpResource, &QPushButton::clicked, this, [this]() { emit navigateTo(3); });
    // 点击“BOSS战斗”按钮 → 跳转到索引 4。
    connect(ui->btn_bossBattle, &QPushButton::clicked, this, [this]() { emit navigateTo(4); });
    // 点击“游玩模拟”按钮 → 跳转到索引 5。
    connect(ui->btn_playTest, &QPushButton::clicked, this, [this]() { emit navigateTo(5); });
    // 点击“退出”按钮 → 直接连接到 QApplication::quit，结束整个程序的事件循环。
    // 这里的接收者是 qApp（当前 QApplication 全局实例），无需自定义槽。
    connect(ui->btn_exit, &QPushButton::clicked, qApp, &QApplication::quit);
}
