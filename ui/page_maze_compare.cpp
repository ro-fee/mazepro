// ============================================================================
// page_maze_compare.cpp —— 迷宫对比页面实现
// ----------------------------------------------------------------------------
// 本文件负责：搭建两张表格与四个缩略图（setupUI）、把按钮和下拉框接到槽
// （setupConnections）、从 MazeManager 读出四个迷宫并填表填图（loadMazes）、
// 弹出单个迷宫的详情大图（onDetail）、以及选定“最优迷宫”并写回管理器（onConfirm）。
// ============================================================================

#include "page_maze_compare.h"       // 本页面声明
#include "ui_page_maze_compare.h"    // uic 生成的界面代码
#include <QDialog>                   // 详情弹窗使用的对话框
#include <QVBoxLayout>               // 垂直布局，用于排列弹窗内控件
#include <QLabel>                    // 文本标签，用于显示迷宫属性文字
#include <QShowEvent>                // showEvent 参数类型
#include <QDialogButtonBox>          // 对话框标准按钮（这里放一个 OK 按钮）

// ========== 构造与析构 ==========

page_maze_compare::page_maze_compare(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::page_maze_compare)
{
    ui->setupUi(this);        // 构建界面控件
    setupUI();                // 配置表格表头、行列数、缩略图模式
    setupConnections();       // 绑定按钮/下拉框到对应槽
}

page_maze_compare::~page_maze_compare()
{
    delete ui;
}

void page_maze_compare::setupUI()
{
    // 对比表格：算法 | 时间复杂度 | 空间复杂度 | 分支度 | 路径长度
    // QStringList 存放 5 个表头文字，随后设定列数、写入表头、设定 4 行（对应四种算法）。
    QStringList headers = {"算法", "时间复杂度", "空间复杂度", "分支度", "路径长度"};
    ui->table_compare->setColumnCount(5);                     // 设为 5 列
    ui->table_compare->setHorizontalHeaderLabels(headers);    // 应用水平表头文字
    ui->table_compare->setRowCount(4);                        // 4 行：四种算法各占一行

    // 连通性验证表格：算法 | 无孤立区域 | 唯一通路
    QStringList connHeaders = {"算法", "无孤立区域", "唯一通路"};
    ui->table_connectivity->setColumnCount(3);                    // 3 列
    ui->table_connectivity->setHorizontalHeaderLabels(connHeaders);
    ui->table_connectivity->setRowCount(4);                       // 4 行

    // 设置缩略图控件为缩略图模式
    // MazeGridWidget 支持多种绘制模式，ThumbnailMode 表示以“缩略图”方式紧凑绘制，
    // 只画出迷宫大致形态，不画玩家、路径等交互元素。
    ui->widget_thumb_0->setDrawMode(ThumbnailMode);
    ui->widget_thumb_1->setDrawMode(ThumbnailMode);
    ui->widget_thumb_2->setDrawMode(ThumbnailMode);
    ui->widget_thumb_3->setDrawMode(ThumbnailMode);
}

void page_maze_compare::setupConnections()
{
    // “返回”按钮：发 navigateTo(0) 请求回到首页。
    connect(ui->btn_back, &QPushButton::clicked, this, [this]() { emit navigateTo(0); });
    // 四个“详情”按钮：各自用 lambda 捕获固定索引，点击后调用 onDetail(该索引)，
    // 从而弹出对应算法迷宫的详情窗口。
    connect(ui->btn_detail_0, &QPushButton::clicked, this, [this]() { onDetail(0); });
    connect(ui->btn_detail_1, &QPushButton::clicked, this, [this]() { onDetail(1); });
    connect(ui->btn_detail_2, &QPushButton::clicked, this, [this]() { onDetail(2); });
    connect(ui->btn_detail_3, &QPushButton::clicked, this, [this]() { onDetail(3); });
    // 最优迷宫下拉框：currentIndexChanged 有两个重载（int 与 QString），
    // 这里用 QOverload<int>::of(...) 显式选中“带 int 参数”的那一个，接到 onBestMazeChanged。
    connect(ui->combo_bestMaze, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &page_maze_compare::onBestMazeChanged);
    // “选定”按钮：确认当前下拉框选择，把最优迷宫索引写回 MazeManager。
    connect(ui->btn_confirm, &QPushButton::clicked, this, &page_maze_compare::onConfirm);
}

// ========== 数据加载 ==========

void page_maze_compare::loadMazes()
{
    auto mgr = MazeManager::instance();   // 取全局迷宫管理器单例
    // 下面四个数组都以“算法索引 0~3”对齐：
    // algoNames 是算法中文名；timeComplex/spaceComplex 是各算法的时间/空间复杂度（硬编码常量，
    // 反映理论分析结果，而非运行时测量）。
    QString algoNames[] = {"分治法", "贪心(MST)", "回溯(DFS)", "分支限界(BFS)"};
    QString timeComplex[] = {"O(n²logn)", "O(n²logn)", "O(n²)", "O(n²)"};
    QString spaceComplex[] = {"O(n²)", "O(n²)", "O(n²)", "O(n²)"};
    // 把四个缩略图控件收进数组，便于用循环下标统一访问。
    MazeGridWidget *thumbs[] = {
        ui->widget_thumb_0, ui->widget_thumb_1,
        ui->widget_thumb_2, ui->widget_thumb_3
    };
    // 四个信息标签数组，用于显示每个迷宫的“尺寸 | 路径长度”。
    QLabel *infoLabels[] = {
        ui->label_info_0, ui->label_info_1,
        ui->label_info_2, ui->label_info_3
    };

    // 获取迷宫尺寸（用于统一显示）
    // 遍历四个迷宫，取第一个已生成迷宫的尺寸作为整体尺寸，取到后立即 break。
    int loadedSize = 0;
    for (int i = 0; i < 4; ++i) {
        Maze *maze = mgr->getMaze(i);
        if (maze) {
            loadedSize = maze->size();
            break;
        }
    }

    // 填充每个迷宫的信息
    for (int i = 0; i < 4; ++i) {
        // 前三列填“固定信息”：算法名、时间复杂度、空间复杂度。
        // new QTableWidgetItem(...) 创建的单元格项，其所有权移交给表格，由表格负责释放。
        ui->table_compare->setItem(i, 0, new QTableWidgetItem(algoNames[i]));
        ui->table_compare->setItem(i, 1, new QTableWidgetItem(timeComplex[i]));
        ui->table_compare->setItem(i, 2, new QTableWidgetItem(spaceComplex[i]));

        // 连通性表第 0 列也先填算法名。
        ui->table_connectivity->setItem(i, 0, new QTableWidgetItem(algoNames[i]));

        Maze *maze = mgr->getMaze(i);   // 取第 i 种算法对应的迷宫（可能为空）
        thumbs[i]->setMaze(maze);        // 把迷宫交给缩略图控件绘制（空则清空显示）
        if (maze) {
            // 迷宫已存在：填写运行时统计出的数据。
            // 信息标签显示“尺寸×尺寸 | 路径:路径长度”。
            infoLabels[i]->setText(QString("%1×%1 | 路径:%2")
                                       .arg(maze->size()).arg(maze->computePathLength()));
            // 分支度列：countBranches() 计算迷宫中分叉点数量，用 QString::number 转文本。
            ui->table_compare->setItem(i, 3,
                new QTableWidgetItem(QString::number(maze->countBranches())));
            // 路径长度列：computePathLength() 计算起点到终点的路径长度。
            ui->table_compare->setItem(i, 4,
                new QTableWidgetItem(QString::number(maze->computePathLength())));
            // 连通性列：isConnected() 为真表示无孤立区域，用三元表达式选“通过/失败”文字。
            ui->table_connectivity->setItem(i, 1,
                new QTableWidgetItem(maze->isConnected() ? "√ 通过" : "× 失败"));
            // 唯一通路列：hasUniquePath() 为真表示起终点之间只有一条通路。
            ui->table_connectivity->setItem(i, 2,
                new QTableWidgetItem(maze->hasUniquePath() ? "√ 通过" : "× 存在分支"));
        } else {
            // 迷宫尚未生成：所有数据列用占位符“-”填充，信息标签显示“未生成”。
            infoLabels[i]->setText("未生成");
            ui->table_compare->setItem(i, 3, new QTableWidgetItem("-"));
            ui->table_compare->setItem(i, 4, new QTableWidgetItem("-"));
            ui->table_connectivity->setItem(i, 1, new QTableWidgetItem("-"));
            ui->table_connectivity->setItem(i, 2, new QTableWidgetItem("-"));
        }
    }

    // 若至少有一个迷宫已生成（尺寸大于 0），在页面顶部统一显示迷宫尺寸。
    if (loadedSize > 0)
        ui->label_size->setText(QString("迷宫尺寸：%1×%1").arg(loadedSize));
}

// ========== 详情弹窗 ==========

void page_maze_compare::onDetail(int index)
{
    Maze *maze = MazeManager::instance()->getMaze(index);  // 取指定算法的迷宫
    if (!maze) {
        // 若尚未取到，先主动刷新一次数据再重试；仍为空则直接返回，不弹窗。
        loadMazes();  // 尝试自动加载
        maze = MazeManager::instance()->getMaze(index);
        if (!maze) return;
    }

    // 创建弹窗显示迷宫详情
    // QDialog 在栈上创建，以 this 为父；后续用 exec() 以模态方式显示。
    QDialog dlg(this);
    dlg.setWindowTitle(maze->algorithmName() + " - 详情");   // 标题拼上算法名
    dlg.resize(500, 550);                                     // 设定弹窗初始大小
    // 给弹窗建一个垂直布局；把 &dlg 作为父，控件将自上而下排列。
    QVBoxLayout *layout = new QVBoxLayout(&dlg);

    // 大尺寸迷宫预览
    // 新建一个迷宫绘制控件（默认模式，非缩略图），放大显示整座迷宫。
    MazeGridWidget *bigWidget = new MazeGridWidget(&dlg);
    bigWidget->setMaze(maze);                 // 绑定要绘制的迷宫
    bigWidget->setMinimumSize(450, 450);      // 保证足够大的显示区域
    layout->addWidget(bigWidget);             // 加入布局

    // 迷宫属性信息
    // 用 QString 逐段拼接多行文本：算法、尺寸、路径长度、分支度、连通性、唯一通路。
    // %2×%2 中两个 %2 都会被同一个 arg(size) 填入，故显示为“n×n”。
    QString info = QString("算法：%1\n尺寸：%2×%2\n")
                       .arg(maze->algorithmName()).arg(maze->size());
    info += QString("路径长度：%1\n分支度：%2\n")
                .arg(maze->computePathLength()).arg(maze->countBranches());
    info += QString("连通性：%1\n唯一通路：%2\n")
                .arg(maze->isConnected() ? "√" : "×")
                .arg(maze->hasUniquePath() ? "√" : "×");

    // 把拼好的信息文本放进标签，加入布局。
    QLabel *infoLabel = new QLabel(info, &dlg);
    layout->addWidget(infoLabel);

    // 标准“确定”按钮盒。把它的 accepted 信号接到对话框的 accept 槽，
    // 用户点 OK 即关闭弹窗（exec 返回）。
    QDialogButtonBox *btn = new QDialogButtonBox(QDialogButtonBox::Ok, &dlg);
    connect(btn, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    layout->addWidget(btn);

    // 以模态方式运行对话框：会阻塞在此，直到用户关闭它才继续往下执行。
    dlg.exec();
}

// ========== 最优迷宫选择 ==========

// 当下拉框选择变化时触发：仅用于在界面上“预览”所选迷宫的理由说明，
// 并不真正写回管理器（真正的确认在 onConfirm 里）。
void page_maze_compare::onBestMazeChanged(int index)
{
    if (index < 0 || index >= 4) return;   // 越界保护

    Maze *selected = MazeManager::instance()->getMaze(index);  // 取所选迷宫
    if (selected) {
        // 在 label_reason 上显示所选算法及其分支度、路径长度，作为选择依据提示。
        ui->label_reason->setText(
            QString("已选择：%1 — 分支度%2，路径长度%3")
                .arg(selected->algorithmName())
                .arg(selected->countBranches())
                .arg(selected->computePathLength()));
    }
}

void page_maze_compare::onConfirm()
{
    // 确认选定迷宫，后续的DP计算和游玩模拟都将使用此迷宫
    int idx = ui->combo_bestMaze->currentIndex();          // 读取下拉框当前选中索引
    MazeManager::instance()->setBestMazeIndex(idx);         // 把“最优迷宫索引”写回全局管理器
    Maze *maze = MazeManager::instance()->getMaze(idx);     // 取该迷宫用于回显
    if (maze) {
        // 顶部标签更新为“已选定：算法名 - n×n”。
        ui->label_size->setText(
            QString("已选定：%1 - %2×%2")
                .arg(maze->algorithmName()).arg(maze->size()));
    }
    // 主动发出管理器的 bestMazeChanged 信号，通知其它页面（DP、游玩等）最优迷宫已变更，
    // 让它们据此刷新自身数据。
    emit MazeManager::instance()->bestMazeChanged(idx);
}

// 供外部调用的刷新入口，内部直接重新加载全部迷宫数据。
void page_maze_compare::refreshAll()
{
    loadMazes();
}

// ========== 事件处理 ==========

void page_maze_compare::showEvent(QShowEvent *event)
{
    // 先调用基类实现，保证 Qt 的标准显示处理照常进行。
    QWidget::showEvent(event);
    loadMazes();  // 每次进入页面时刷新迷宫数据
}
