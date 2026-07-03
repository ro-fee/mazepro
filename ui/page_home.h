// ============================================================================
// page_home.h —— 首页（主菜单）页面的类声明
// ----------------------------------------------------------------------------
// 首页是应用启动后看到的第一个界面，本质上是一个“功能入口大厅”：
// 上面摆着几个大按钮，点击后通过 navigateTo 信号请求主窗口切换到对应功能页。
// 它自己不做任何业务逻辑，只负责“告诉外界用户想去哪一页”。
// ============================================================================

#ifndef PAGE_HOME_H          // 头文件保护宏：防止同一头文件被重复包含
#define PAGE_HOME_H

#include <QWidget>           // 所有可视页面的基类

// 前置声明 Qt Designer 自动生成的 UI 类。
// .ui 文件经 uic 工具编译后会生成 Ui::page_home，里面持有界面上的各个控件指针。
namespace Ui {
class page_home;
}

// 首页类，继承自 QWidget（可作为独立页面嵌入 QStackedWidget 中）。
class page_home : public QWidget
{
    Q_OBJECT   // Qt 元对象宏：启用信号槽机制，凡是定义信号/槽的类都必须写它

public:
    // 构造函数。explicit 禁止隐式类型转换；parent 指定父对象，
    // 用于 Qt 的对象树内存管理（父对象销毁时会自动销毁子对象）。
    explicit page_home(QWidget *parent = nullptr);
    ~page_home();   // 析构函数：释放 ui 所占用的内存

signals:
    // 导航信号：当用户点击某个功能按钮时发出，参数为目标页面索引。
    // 该信号本身没有函数体，由 Qt 的 moc 自动生成实现，emit 时通知所有已连接的槽。
    void navigateTo(int pageIndex);

private:
    void setupConnections();     // 建立按钮点击与 navigateTo 信号之间的连接
    Ui::page_home *ui;           // 指向 UI 对象的指针，通过它访问界面上的控件
};

#endif // PAGE_HOME_H
