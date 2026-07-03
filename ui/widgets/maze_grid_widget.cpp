// ============================================================================
// 文件：maze_grid_widget.cpp —— 迷宫网格绘制控件的实现
// ----------------------------------------------------------------------------
// 本文件实现头文件里声明的所有函数，核心是 paintEvent 及其分发出去的四种
// 绘制函数。阅读顺序建议：构造 -> 公开接口(setXxx) -> paintEvent(绘制入口)
// -> 三个 drawXxx -> drawCell。
// ============================================================================
#include "maze_grid_widget.h"
#include <QPainter>  // 绘图核心类
#include <QPen>      // 画笔：控制线条颜色、粗细（描边用）
#include <QBrush>    // 画刷：控制填充颜色（填充图形内部用）
#include <QFont>     // 字体：控制文字大小、粗细
#include <QtMath>    // 数学函数，如 qAbs（绝对值）、qMin/qMax

// ========== 构造 ==========

// 构造函数：使用成员初始化列表（冒号后面的部分）给每个成员变量赋初值，
// 这比在函数体内赋值更高效，且顺序须与头文件声明顺序一致
MazeGridWidget::MazeGridWidget(QWidget *parent)
    : QWidget(parent)          // 先调用基类 QWidget 构造，接管父子关系
    , m_maze(nullptr)          // 初始没有迷宫数据，空指针
    , m_drawMode(NormalMode)   // 默认普通绘制模式
    , m_dpMode(false)          // 默认不显示 DP 叠加层
    , m_currentStep(-1)        // -1 表示显示迷宫最终状态（非回放某一步）
    , m_fogMode(false)         // 默认关闭战争迷雾
    , m_playerPos(0, 0)        // 玩家初始位置在 (行0, 列0)
    , m_highlightCell(-1, -1)  // 高亮格子初始为无效坐标
    , m_hasHighlight(false)    // 初始无高亮
{
    // 设定控件最小尺寸，防止被布局压缩到看不清迷宫
    setMinimumSize(200, 200);
}

// ========== 公开接口 ==========
// 下面这些 setXxx 都是同一套路：保存新数据到成员变量，然后调用 update()。
// update() 不会立刻重绘，而是向 Qt 事件循环投递一个重绘请求，稍后统一回调
// paintEvent，从而把多次连续设置合并成一次绘制，避免重复刷新。

// 设置要显示的迷宫，并重置与旧迷宫相关的状态
void MazeGridWidget::setMaze(Maze *maze)
{
    m_maze = maze;         // 记录迷宫指针（只借用，不负责释放）
    m_currentStep = -1;    // 回到“显示最终状态”，取消上一个迷宫遗留的回放步
    m_explored.clear();    // 清空探索记录，新迷宫从零开始探索
    update();  // 触发重绘
}

// 设置玩家所在格子（row=行，col=列）
void MazeGridWidget::setPlayerPos(int row, int col)
{
    m_playerPos = QPoint(row, col);       // 注意：这里把行存进 x()、列存进 y()
    m_explored.insert(QPoint(row, col));  // 走过的格子加入探索集合（用于迷雾）
    update();
}

// 开关 DP 显示模式（同时切换实际绘制模式）
void MazeGridWidget::setDPMode(bool enabled)
{
    m_dpMode = enabled;
    if (enabled) m_drawMode = DPMode;     // DP模式下显示最优路径和价值表
    else m_drawMode = NormalMode;         // 关闭则退回普通模式
    update();
}

// 传入 DP 价值表（二维数组，每格一个整数价值）
void MazeGridWidget::setDPValues(const QVector<QVector<int>> &values)
{
    m_dpValues = values;
    update();
}

// 传入最优路径（一串格子坐标，绘制时连成金色折线）
void MazeGridWidget::setOptimalPath(const QVector<QPoint> &path)
{
    m_optimalPath = path;
    update();
}

// 设置当前回放到的生成步骤下标（>=0 时显示该步快照，-1 显示最终迷宫）
void MazeGridWidget::setCurrentStep(int step)
{
    m_currentStep = step;
    update();
}

// 开关战争迷雾
void MazeGridWidget::setFogMode(bool enabled)
{
    m_fogMode = enabled;
    update();
}

// 直接整体替换“已探索格子”集合（例如从存档恢复）
void MazeGridWidget::setExplored(const QSet<QPoint> &explored)
{
    m_explored = explored;
    update();
}

// 直接设置绘制模式（普通/DP/游玩/缩略图）
void MazeGridWidget::setDrawMode(DrawMode mode)
{
    m_drawMode = mode;
    update();
}

// 高亮某个格子（教学演示时用红框标出当前讲解的格子）
void MazeGridWidget::setHighlightCell(int row, int col)
{
    m_highlightCell = QPoint(row, col);  // x() 存行，y() 存列
    m_hasHighlight = true;               // 打开高亮开关，绘制时才会画红框
    update();
}

// ========== 绘制入口 ==========

// 绘制事件：Qt 需要刷新界面时回调此函数。参数（QPaintEvent*）这里没用到
// 名字，因此省略。所有绘制都必须在这里（或它调用的函数里）完成。
void MazeGridWidget::paintEvent(QPaintEvent *)
{
    // 创建绑定到本控件(this)的画家对象，之后所有绘制都通过它进行；
    // painter 在函数结束时自动析构并把内容刷到屏幕
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, false);  // 像素风格，关闭抗锯齿

    // 无迷宫数据时显示提示文字
    if (!m_maze) {
        painter.fillRect(rect(), QColor("#E0E0E0"));   // rect() 是整个控件区域，填浅灰底
        painter.setPen(QColor("#999999"));             // 设置文字颜色为中灰
        painter.drawText(rect(), Qt::AlignCenter, "暂无迷宫数据");  // 居中提示
        return;   // 没数据可画，直接返回
    }

    int n = m_maze->size();   // 迷宫是 n×n 的方阵，n 为边长（格子数）
    if (n <= 0) return;       // 防御：尺寸非法则不绘制，避免除以 0

    // 计算单元格大小（正方形），取宽高中的较小值
    // width()/n 是按控件宽度平分能给每格多少像素，height()/n 同理按高度
    int cellW = width() / n;
    int cellH = height() / n;
    int side = qMin(cellW, cellH);  // 取较小者，保证格子是正方形且不超出控件
    cellW = side;                   // 统一宽
    cellH = side;                   // 统一高

    // 将迷宫居中绘制：迷宫实际占 n*cellW 宽，控件多出来的空白左右均分即为偏移
    int offsetX = (width() - n * cellW) / 2;
    int offsetY = (height() - n * cellH) / 2;
    // translate 平移坐标系原点，此后所有绘制坐标都相对迷宫左上角(0,0)，
    // 无需再手动加偏移，绘制逻辑更简洁
    painter.translate(offsetX, offsetY);

    // 背景色：先把整块迷宫区域铺成深灰，作为格子之间缝隙/未画到处的底色
    painter.fillRect(0, 0, n * cellW, n * cellH, QColor("#3A3A3A"));

    // 根据绘制模式选择不同的绘制方法（策略分发）
    switch (m_drawMode) {
    case ThumbnailMode:
        drawThumbnail(painter, cellW, cellH);  // 缩略图模式（简化绘制）
        break;
    case PlayMode:
        drawPlay(painter, cellW, cellH);       // 游玩模式（含迷雾和玩家位置）
        break;
    default:
        // NormalMode 和 DPMode 都走这里（DP 叠加层由 m_dpMode 内部再判断）
        drawNormal(painter, cellW, cellH);     // 正常模式（含DP覆盖层）
        break;
    }
}

// ========== 正常模式绘制 ==========

// 普通/DP 模式绘制：画整张迷宫，并在 DP 模式下叠加价值数字、最优路径连线，
// 最后按需画高亮红框。
void MazeGridWidget::drawNormal(QPainter &painter, int cellW, int cellH)
{
    int n = m_maze->size();       // 迷宫边长
    auto grid = m_maze->grid();   // 取当前迷宫格子二维数组（最终状态）

    // 如果有步骤快照，使用快照的格子状态（用于回放生成过程）
    // 三目运算：当 m_currentStep 落在有效步骤范围内，取该步的格子快照；
    // 否则用最终的 grid。用引用(&)避免复制整张地图
    auto &visibleGrid = (m_currentStep >= 0 && m_currentStep < m_maze->steps().size())
                         ? m_maze->steps()[m_currentStep].gridSnapshot
                         : grid;

    // 绘制每个格子（双重循环遍历 n×n）
    for (int r = 0; r < n; ++r) {
        for (int c = 0; c < n; ++c) {
            bool onPath = false;
            // 如果在DP模式下且该格子在最优路径上，标记为路径格子（后面会高亮底色）
            if (m_dpMode && m_optimalPath.contains(QPoint(r, c)))
                onPath = true;
            // 用可见网格（快照或最终）中该格的类型来绘制这一格
            drawCell(painter, r, c, cellW, cellH, visibleGrid[r][c], onPath);
        }
    }

    // DP模式下绘制价值表覆盖层（在每格左上角写上该格的 DP 数值）
    if (m_dpMode && !m_dpValues.isEmpty()) {
        QFont f = painter.font();
        f.setPointSize(qMax(6, cellW / 3));  // 根据单元格大小自适应字体，最小 6 号
        painter.setFont(f);
        painter.setPen(QColor("#1A1A1A"));   // 深色字，画在浅色格子上清晰
        for (int r = 0; r < n; ++r) {
            for (int c = 0; c < n; ++c) {
                if (grid[r][c] == Wall) continue;  // 墙壁不显示价值
                // 越界保护：只有该坐标在价值表范围内才取值
                if (r < m_dpValues.size() && c < m_dpValues[r].size()) {
                    int val = m_dpValues[r][c];
                    // 不可达的格子（价值被设成极小的负数哨兵值）显示X
                    QString txt = (val < -9999) ? "X" : QString::number(val);
                    // 文字矩形：格子内缩 2 像素留白（列号 c 决定 x，行号 r 决定 y）
                    QRect cellRect(c * cellW + 2, r * cellH + 2,
                                   cellW - 4, cellH - 4);
                    // 文字靠左上对齐，避免和格子中央的图标（如 $）重叠
                    painter.drawText(cellRect, Qt::AlignTop | Qt::AlignLeft, txt);
                }
            }
        }
    }

    // 绘制最优路径（金色连线）：把路径上相邻两格的中心点连成线段
    if (m_dpMode && m_optimalPath.size() > 1) {
        QPen oldPen = painter.pen();               // 先保存当前画笔，画完还原
        QPen pathPen(QColor("#FFD700"), 2);        // 金色、线宽 2 像素
        painter.setPen(pathPen);
        // 从第 2 个点(i=1)开始，每次连接前一个点和当前点
        for (int i = 1; i < m_optimalPath.size(); ++i) {
            // 坐标点里 x()=行、y()=列；转成像素时：列*宽 得到 x，行*高 得到 y，
            // 再加半格(cellW/2、cellH/2) 落到格子中心
            int x1 = m_optimalPath[i-1].y() * cellW + cellW/2;
            int y1 = m_optimalPath[i-1].x() * cellH + cellH/2;
            int x2 = m_optimalPath[i].y() * cellW + cellW/2;
            int y2 = m_optimalPath[i].x() * cellH + cellH/2;
            painter.drawLine(x1, y1, x2, y2);      // 画中心到中心的线段
        }
        painter.setPen(oldPen);                    // 还原画笔
    }

    // 高亮当前演示步骤的格子（红色半透明覆盖 + 红边框）
    if (m_hasHighlight && m_highlightCell.x() >= 0) {
        // 同样 y()=列决定 x 像素，x()=行决定 y 像素
        int hx = m_highlightCell.y() * cellW;
        int hy = m_highlightCell.x() * cellH;
        // 半透明红（第四个参数 100 是 alpha 透明度）盖在格子上，透出底色
        painter.fillRect(hx, hy, cellW, cellH, QColor(255, 80, 80, 100));
        painter.setPen(QPen(QColor("#FF2020"), 3));         // 3 像素粗红边
        // 边框内缩 1 像素画，避免线宽被格子边缘裁掉一半
        painter.drawRect(hx + 1, hy + 1, cellW - 2, cellH - 2);
    }
}

// ========== 缩略图模式绘制 ==========

// 缩略图模式绘制：用于对比页面等需要小图预览的场合，绘制被大幅简化——
// 不写文字、不做高亮，只用纯色块表示格子类型，金币/陷阱用极简小图标点缀。
void MazeGridWidget::drawThumbnail(QPainter &painter, int cellW, int cellH)
{
    int n = m_maze->size();
    auto grid = m_maze->grid();

    for (int r = 0; r < n; ++r) {
        for (int c = 0; c < n; ++c) {
            QColor color;
            // 按格子类型选底色（缩略图用一套更暗淡的配色）
            switch (grid[r][c]) {
            case Wall: color = QColor("#3A3A3A"); break;       // 墙壁：深灰色
            case Path: color = QColor("#E8D5B7"); break;       // 路径：米色
            case Start: color = QColor("#00AA00"); break;       // 起点：绿色
            case End: case Boss: color = QColor("#CC0000"); break; // 终点：红色
            case Coin: color = QColor("#E8D5B7"); break;       // 金币与路径同色，用小圆点标记
            case Trap: color = QColor("#E8D5B7"); break;       // 陷阱与路径同色，用X标记
            }
            // 填充该格底色（c 列 -> x，r 行 -> y）
            painter.fillRect(c * cellW, r * cellH, cellW, cellH, color);

            // 金币：金色小圆点
            if (grid[r][c] == Coin) {
                painter.setBrush(QColor("#FFD700"));   // 金色填充
                painter.setPen(Qt::NoPen);             // 不描边，只有实心圆
                // 以格子中心为圆心（用浮点 /2.0 更精确），半径为格子的 1/4
                painter.drawEllipse(QPointF(c * cellW + cellW/2.0,
                                            r * cellH + cellH/2.0),
                                    cellW / 4.0, cellH / 4.0);
            // 陷阱：紫色X标记
            } else if (grid[r][c] == Trap) {
                painter.setPen(QPen(QColor("#8B00FF"), 1));  // 紫色 1 像素线
                int cx = c * cellW + cellW/2;  // 格子中心 x
                int cy = r * cellH + cellH/2;  // 格子中心 y
                int r2 = cellW / 3;            // X 每条线从中心向外延伸的半长
                // 两条对角线交叉成 X：左上到右下、右上到左下
                painter.drawLine(cx - r2, cy - r2, cx + r2, cy + r2);
                painter.drawLine(cx + r2, cy - r2, cx - r2, cy + r2);
            }
        }
    }
}

// ========== 游玩模式绘制 ==========

// 游玩模式绘制：带战争迷雾，只显示玩家周围和已探索过的区域，其余用黑块遮住；
// 最后在玩家所在格画一个蓝色圆形并标注字母 P。
void MazeGridWidget::drawPlay(QPainter &painter, int cellW, int cellH)
{
    int n = m_maze->size();
    auto grid = m_maze->grid();

    for (int r = 0; r < n; ++r) {
        for (int c = 0; c < n; ++c) {
            // 战争迷雾：玩家周围3×3区域始终可见，已探索区域也保持可见
            if (m_fogMode) {
                // 玩家位置：x() 是玩家行、y() 是玩家列。当前格与玩家的行差、
                // 列差都不超过 1，即落在以玩家为中心的 3×3 方块内，算作视野内
                bool inSight = qAbs(r - m_playerPos.x()) <= 1
                            && qAbs(c - m_playerPos.y()) <= 1;
                // 既不在视野内、也没探索过的格子 -> 用近黑色盖住并跳过绘制
                if (!inSight && !m_explored.contains(QPoint(r, c))) {
                    painter.fillRect(c * cellW, r * cellH, cellW, cellH, QColor("#1A1A1A"));
                    continue;   // 跳到下一格，不画真实内容（保持未知）
                }
            }

            // 可见格子：正常绘制（游玩模式不高亮路径，故最后一个参数传 false）
            drawCell(painter, r, c, cellW, cellH, grid[r][c], false);
        }
    }

    // 绘制玩家（蓝色圆形+P标记）
    if (m_playerPos.x() >= 0 && m_playerPos.y() >= 0) {   // 玩家坐标有效才画
        int px = m_playerPos.y() * cellW + cellW / 2;     // 玩家格中心 x（列->x）
        int py = m_playerPos.x() * cellH + cellH / 2;     // 玩家格中心 y（行->y）
        int pr = qMin(cellW, cellH) * 2 / 5;              // 圆半径 = 格边长的 2/5

        painter.setBrush(QColor("#4169E1"));         // 皇家蓝填充
        painter.setPen(QPen(QColor("#000080"), 1));  // 深蓝 1 像素描边
        painter.drawEllipse(QPoint(px, py), pr, pr); // 以中心画正圆（x/y 半径相同）

        painter.setPen(QColor("white"));             // 白色文字，画在蓝圆上醒目
        QFont f = painter.font();
        f.setBold(true);                             // 加粗
        f.setPointSize(qMax(6, pr * 2 / 3));         // 字号随圆大小缩放，最小 6
        painter.setFont(f);
        // 文字矩形正好套住圆（中心 ± 半径），居中显示字母 P
        painter.drawText(QRect(px - pr, py - pr, pr * 2, pr * 2),
                         Qt::AlignCenter, "P");
    }
}

// ========== 绘制单个格子 ==========

// 绘制单个格子：先按类型铺底色，再在格子中央画对应图标（起/终 文字、
// 金币圆圈加 $、陷阱紫色 X）。这是所有绘制模式共用的最底层单元。
// 参数 r/c 是行列下标，cellW/cellH 是格子像素尺寸，type 是格子类型，
// isOnPath 表示是否在最优路径上（是则底色略微提亮）。
void MazeGridWidget::drawCell(QPainter &painter, int r, int c, int cellW, int cellH,
                               CellType type, bool isOnPath)
{
    // 根据格子类型选择背景色（游玩/普通模式用的这套配色比缩略图更鲜艳）
    QColor bgColor;
    switch (type) {
    case Wall: bgColor = QColor("#8B7355"); break;          // 墙壁：棕色
    case Path: bgColor = QColor("#F5E6CA"); break;          // 路径：浅米色
    case Start: bgColor = QColor("#00FF00"); break;          // 起点：亮绿色
    case End: case Boss: bgColor = QColor("#FF0000"); break; // 终点：红色
    case Coin: bgColor = QColor("#F5E6CA"); break;           // 金币：与路径同色
    case Trap: bgColor = QColor("#F5E6CA"); break;           // 陷阱：与路径同色
    }

    // 在最优路径上的格子稍微高亮（lighter(120) 把颜色提亮到原来的 120%）
    if (isOnPath)
        bgColor = bgColor.lighter(120);

    // 铺满该格底色（c 列 -> x 像素，r 行 -> y 像素）
    painter.fillRect(c * cellW, r * cellH, cellW, cellH, bgColor);

    // 绘制格子图标前先设置字体
    QFont f = painter.font();
    int fs = qMax(8, qMin(cellW, cellH) / 2);  // 字号取格边长一半，最小 8 号
    f.setPointSize(fs);
    f.setBold(true);
    painter.setFont(f);

    // 该格的矩形区域，供文字/图标居中定位使用
    QRect cr(c * cellW, r * cellH, cellW, cellH);

    switch (type) {
    case Start:
        // 起点：黑色"起"字
        painter.setPen(QColor("#000000"));
        painter.drawText(cr, Qt::AlignCenter, "起");  // 在格子中央居中
        break;
    case End:
    case Boss:
        // 终点：白色"终"字（Boss 格与终点同样处理）
        painter.setPen(QColor("#FFFFFF"));
        painter.drawText(cr, Qt::AlignCenter, "终");
        break;
    case Coin: {   // 用大括号开作用域，允许在 case 内定义局部变量
        // 金币：金色圆形 + $符号
        painter.setPen(Qt::NoPen);            // 圆不描边
        painter.setBrush(QColor("#FFD700"));  // 金色填充
        int margin = qMax(2, cellW / 6);      // 圆相对格子四周留的边距
        // adjusted 把矩形四边各内缩 margin，得到略小的圆
        painter.drawEllipse(cr.adjusted(margin, margin, -margin, -margin));
        painter.setPen(QColor("#000000"));    // $ 用黑色
        painter.setBrush(Qt::NoBrush);        // 写字不需要填充刷
        f.setPointSize(qMax(6, fs / 2));      // $ 字号比图标字号小一半
        painter.setFont(f);
        painter.drawText(cr, Qt::AlignCenter, "$");  // 居中写 $
        break;
    }
    case Trap: {
        // 陷阱：紫色X标记
        // 线宽随格子放大，至少 1 像素
        painter.setPen(QPen(QColor("#8B00FF"), qMax(1, cellW / 15)));
        int cx = c * cellW + cellW/2;   // 格子中心 x
        int cy = r * cellH + cellH/2;   // 格子中心 y
        int l = qMax(3, cellW / 4);     // X 的总长度（对角线跨度）
        // 两条线各以中心为准、向两侧延伸 l/2，交叉成 X
        painter.drawLine(cx - l/2, cy - l/2, cx + l/2, cy + l/2);  // 左上->右下
        painter.drawLine(cx + l/2, cy - l/2, cx - l/2, cy + l/2);  // 右上->左下
        break;
    }
    default:
        // 墙壁、普通路径没有图标，仅底色，什么都不画
        break;
    }
}
