// ============================================================================
// 文件：maze_grid_widget.h —— 迷宫网格绘制控件的类声明
// ----------------------------------------------------------------------------
// 本控件是一个自定义 QWidget，核心职责是把一个 Maze（迷宫数据模型）用
// QPainter 画到屏幕上。它没有使用 Qt 现成的表格/网格控件，而是完全自己
// 重写 paintEvent 来逐格绘制，这样才能实现像素风格、DP 价值叠加、最优路径
// 连线、战争迷雾等特殊效果。
//
// 该控件支持 4 种绘制模式（见下方 DrawMode 枚举），并通过一系列 setXxx
// 接口接收外部数据（迷宫、玩家位置、DP 表、最优路径等），每次设置后都会
// 调用 update() 请求重绘。
// ============================================================================
#ifndef MAZE_GRID_WIDGET_H   // 头文件保护宏：防止同一头文件被重复包含
#define MAZE_GRID_WIDGET_H

#include <QWidget>    // QWidget：所有可视控件的基类，本控件继承自它
#include <QPainter>   // QPainter：Qt 的 2D 绘图类，用于画矩形、线、文字、圆等
#include <QSet>       // QSet：哈希集合，用来存放“已探索格子”的坐标（迷雾用）
#include "core/maze_base.h"  // 迷宫数据模型 Maze 与格子类型 CellType 的定义

// 绘制模式枚举：决定 paintEvent 走哪一套绘制逻辑
enum DrawMode {
    NormalMode,     // 普通模式：显示迷宫，可叠加DP表格和最优路径
    DPMode,         // DP模式：显示最优路径和每个格子的DP价值
    PlayMode,       // 游玩模式：显示玩家位置、战争迷雾效果
    ThumbnailMode   // 缩略图模式：简化绘制，用于对比页面
};

// 迷宫网格绘制控件
// 负责迷宫的可视化渲染，支持多种绘制模式和交互状态
class MazeGridWidget : public QWidget
{
    Q_OBJECT   // Qt 元对象宏：启用信号槽、运行时类型信息等特性，必须放在类体最前

public:
    // 构造函数。explicit 禁止 QWidget* 隐式转换成本控件，避免误用；
    // parent 是 Qt 的父子对象机制，父控件销毁时会自动销毁本控件
    explicit MazeGridWidget(QWidget *parent = nullptr);

    // 设置迷宫数据（传入指针，控件只引用不拥有该迷宫对象）
    void setMaze(Maze *maze);

    // 游玩模式相关设置
    void setPlayerPos(int row, int col);               // 设置玩家位置
    void setFogMode(bool enabled);                     // 开关战争迷雾
    void setExplored(const QSet<QPoint> &explored);    // 设置已探索格子集合
    void setDrawMode(DrawMode mode);                   // 设置绘制模式

    // DP模式相关设置
    void setDPMode(bool enabled);                                    // 开启DP显示模式
    void setDPValues(const QVector<QVector<int>> &values);          // 设置DP价值表
    void setOptimalPath(const QVector<QPoint> &path);               // 设置最优路径
    void setHighlightCell(int row, int col);                        // 高亮指定格子
    void setCurrentStep(int step);                                   // 设置当前生成步骤

    // 只读访问器：返回当前迷宫指针。const 表示不修改本对象状态，
    // 内联实现（写在头文件里）便于编译器直接展开、省一次函数调用
    Maze* maze() const { return m_maze; }

protected:
    // 重写 QWidget 的绘制事件。凡是需要重绘（首次显示、update() 被调用、
    // 窗口被遮挡后重现等）Qt 都会回调这里。override 让编译器校验签名是否
    // 真的覆盖了基类虚函数，写错会报错
    void paintEvent(QPaintEvent *event) override;  // Qt绘制事件

private:
    // 各模式的绘制实现（私有，仅供 paintEvent 内部分发调用）
    void drawNormal(QPainter &painter, int cellW, int cellH);       // 普通/DP模式
    void drawThumbnail(QPainter &painter, int cellW, int cellH);    // 缩略图模式
    void drawPlay(QPainter &painter, int cellW, int cellH);         // 游玩模式

    // 绘制单个格子（含图标）。所有模式最终都通过它来画一个格子的底色和图标
    void drawCell(QPainter &painter, int r, int c, int cellW, int cellH,
                  CellType type, bool isOnPath);

    // 数据成员（成员变量统一用 m_ 前缀，便于和局部变量区分）
    Maze *m_maze;                        // 当前显示的迷宫
    DrawMode m_drawMode;                 // 当前绘制模式
    bool m_dpMode;                       // DP模式开关
    QVector<QVector<int>> m_dpValues;   // DP价值表
    QVector<QPoint> m_optimalPath;      // 最优路径点序列
    int m_currentStep;                   // 当前回放步骤（-1表示显示最终状态）
    bool m_fogMode;                      // 战争迷雾开关
    QSet<QPoint> m_explored;            // 已探索格子集合
    QPoint m_playerPos;                  // 玩家位置
    QPoint m_highlightCell;             // 高亮格子位置
    bool m_hasHighlight;                 // 是否有高亮格子
};

#endif // MAZE_GRID_WIDGET_H
