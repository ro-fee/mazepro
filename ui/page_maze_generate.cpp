// ============================================================================
// page_maze_generate.cpp —— 迷宫生成页面实现
// ----------------------------------------------------------------------------
// 关键机制：
//   - QButtonGroup 把四个单选按钮做成互斥组，并给每个按钮绑定一个 id（0~3），
//     selectedAlgorithm() 直接返回被选中按钮的 id 作为算法索引；
//   - m_currentStep 表示当前回放到第几帧，-1 是特殊值表示“最终完成态”；
//   - m_playTimer 每 500ms 触发一次 onTimerTick，把 m_currentStep 往后推一帧，
//     实现自动播放；到达末帧或离开页面时停止。
// ============================================================================

#include "page_maze_generate.h"      // 本页面声明
#include "ui_page_maze_generate.h"   // uic 生成的界面代码
#include <QMessageBox>               // 弹出提示框（如“尚未生成”）
#include <QHideEvent>                // hideEvent 的参数类型

// ========== 构造与析构 ==========

page_maze_generate::page_maze_generate(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::page_maze_generate)
    , m_currentStep(-1)          // 初始为 -1：表示显示迷宫的最终完成状态
    , m_currentViewMaze(-1)      // 初始为 -1：表示当前没有正在查看的迷宫
{
    ui->setupUi(this);
    // 回放定时器，每500ms播放一步
    // 以 this 为父，随页面销毁自动清理；setInterval 设定触发周期为 500 毫秒。
    m_playTimer = new QTimer(this);
    m_playTimer->setInterval(500);
    setupUI();
    setupConnections();
}

page_maze_generate::~page_maze_generate()
{
    delete ui;
}

void page_maze_generate::setupUI()
{
    // 算法选择按钮组（互斥单选）
    // QButtonGroup 默认是互斥的：同一时刻组内只能有一个按钮处于选中态。
    // addButton 的第二个参数是自定义 id，这里让 id 恰好等于算法索引 0~3，
    // 之后用 checkedId() 就能直接拿到当前算法编号。
    m_algoGroup = new QButtonGroup(this);
    m_algoGroup->addButton(ui->rb_divide, 0);       // 分治法 → id 0
    m_algoGroup->addButton(ui->rb_greedy, 1);       // 贪心(MST) → id 1
    m_algoGroup->addButton(ui->rb_backtrack, 2);    // 回溯(DFS) → id 2
    m_algoGroup->addButton(ui->rb_branchBound, 3);  // 分支限界(BFS) → id 3

    // 设置迷宫列表表格：算法 | 尺寸 | 状态 | 查看 | 生成
    QStringList headers = {"算法", "尺寸", "状态", "查看", "生成"};
    ui->table_mazeList->setColumnCount(5);
    ui->table_mazeList->setHorizontalHeaderLabels(headers);
    ui->table_mazeList->setRowCount(4);   // 四行对应四种算法

    // 初始化表格内容
    QString algoNames[] = {"分治法", "贪心(MST)", "回溯(DFS)", "分支限界(BFS)"};
    for (int i = 0; i < 4; ++i) {
        // 前三列：算法名固定；尺寸与状态初始为“未知/未生成”。
        ui->table_mazeList->setItem(i, 0, new QTableWidgetItem(algoNames[i]));
        ui->table_mazeList->setItem(i, 1, new QTableWidgetItem("-"));
        ui->table_mazeList->setItem(i, 2, new QTableWidgetItem("未生成"));

        // "查看"按钮
        // 动态创建一个按钮，命名为 btn_view_<i>（objectName 供样式表按前缀匹配上色），
        // 用 setCellWidget 嵌入到该行第 3 列，并存入 m_viewButtons 便于后续连信号。
        QPushButton *btnView = new QPushButton("查看", this);
        btnView->setObjectName(QString("btn_view_%1").arg(i));
        btnView->setMinimumSize(60, 25);
        ui->table_mazeList->setCellWidget(i, 3, btnView);
        m_viewButtons.append(btnView);

        // "生成"按钮
        // 同理创建 btn_gen_<i>，嵌入第 4 列，存入 m_genButtons。
        QPushButton *btnGen = new QPushButton("生成", this);
        btnGen->setObjectName(QString("btn_gen_%1").arg(i));
        btnGen->setMinimumSize(60, 25);
        ui->table_mazeList->setCellWidget(i, 4, btnGen);
        m_genButtons.append(btnGen);
    }

    // 设置列宽
    // 让最后一列自动拉伸填满剩余宽度，其余列给定固定宽度。
    ui->table_mazeList->horizontalHeader()->setStretchLastSection(true);
    ui->table_mazeList->setColumnWidth(0, 100);
    ui->table_mazeList->setColumnWidth(1, 60);
    ui->table_mazeList->setColumnWidth(2, 80);
    ui->table_mazeList->setColumnWidth(3, 70);
    ui->table_mazeList->setColumnWidth(4, 70);
}

void page_maze_generate::setupConnections()
{
    // “返回”按钮回首页；“生成”生成当前选中算法的迷宫；“一键全部”生成四种。
    connect(ui->btn_back, &QPushButton::clicked, this, [this]() { emit navigateTo(0); });
    connect(ui->btn_generate, &QPushButton::clicked, this, &page_maze_generate::onGenerate);
    connect(ui->btn_generateAll, &QPushButton::clicked, this, &page_maze_generate::onGenerateAll);

    // 回放控制按钮
    // 首帧/上一帧/下一帧/末帧分别接到对应的步进槽；自动播放接 onAutoPlay。
    connect(ui->btn_stepFirst, &QPushButton::clicked, this, &page_maze_generate::onStepFirst);
    connect(ui->btn_stepPrev, &QPushButton::clicked, this, &page_maze_generate::onStepPrev);
    connect(ui->btn_stepNext, &QPushButton::clicked, this, &page_maze_generate::onStepNext);
    connect(ui->btn_stepLast, &QPushButton::clicked, this, &page_maze_generate::onStepLast);
    connect(ui->btn_autoPlay, &QPushButton::clicked, this, &page_maze_generate::onAutoPlay);
    // 滑块拖动时其 valueChanged 携带新值触发 onSliderChanged，用于跳转到任意帧。
    connect(ui->slider_progress, &QSlider::valueChanged, this, &page_maze_generate::onSliderChanged);
    // 定时器每到期一次就触发 onTimerTick，自动推进一帧（自动播放的心跳）。
    connect(m_playTimer, &QTimer::timeout, this, &page_maze_generate::onTimerTick);

    // 表格中的查看/生成按钮
    // 循环里用 lambda 捕获“值 i”（而非引用），确保每个按钮记住自己的行号，
    // 点击后分别调用 onViewMaze(i) / onGenMaze(i)。
    for (int i = 0; i < 4; ++i) {
        connect(m_viewButtons[i], &QPushButton::clicked, this, [this, i]() { onViewMaze(i); });
        connect(m_genButtons[i], &QPushButton::clicked, this, [this, i]() { onGenMaze(i); });
    }
}

// ========== 辅助方法 ==========

// 返回当前被选中算法的索引：即按钮组中被勾选按钮的 id（无选中时返回 -1）。
int page_maze_generate::selectedAlgorithm() const
{
    return m_algoGroup->checkedId();
}

Maze* page_maze_generate::createMaze(int algoIndex)
{
    // 获取界面参数
    // 从三个数字微调框读取：迷宫尺寸、金币数量、陷阱数量。
    int size = ui->spin_size->value();
    int coins = ui->spin_coins->value();
    int traps = ui->spin_traps->value();

    // 根据算法索引创建对应的迷宫生成器
    // 各具体类都继承自 Maze（多态），用基类指针统一持有，便于后续以相同接口操作。
    Maze *maze = nullptr;
    switch (algoIndex) {
    case 0: maze = new MazeDivideConquer(); break;  // 分治法
    case 1: maze = new MazeGreedyMST();    break;  // 贪心(MST)
    case 2: maze = new MazeBacktrack();    break;  // 回溯(DFS)
    case 3: maze = new MazeBranchBound();  break;  // 分支限界(BFS)
    }
    if (maze) {
        // 调用虚函数 generate 真正执行生成，同时按参数布置金币与陷阱，
        // 并在内部记录生成步骤（steps）供回放使用。
        maze->generate(size, coins, traps);
    }
    return maze;   // 返回生成好的迷宫（若 algoIndex 非法则为 nullptr）
}

// ========== 生成操作 ==========

void page_maze_generate::onGenerate()
{
    int algo = selectedAlgorithm();   // 取当前选中算法
    if (algo < 0) return;              // 未选任何算法则不生成

    // 创建并保存迷宫
    Maze *maze = createMaze(algo);    // 按所选算法生成迷宫
    if (!maze) return;                 // 创建失败保护

    MazeManager::instance()->setMaze(algo, maze);  // 存入全局管理器（覆盖同索引旧迷宫）
    updateTableRow(algo, maze);                     // 刷新该算法在表格中的尺寸/状态

    // 更新显示
    m_currentViewMaze = algo;         // 记录当前正在查看的迷宫为刚生成的这个
    m_currentStep = -1;               // 回到“最终态”（-1）
    m_playTimer->stop();              // 停止可能正在进行的自动播放
    ui->btn_autoPlay->setText("▶ 自动播放");  // 复位播放按钮文字

    // 设置回放滑块范围
    // 若有生成步骤，把滑块最大值设为“步数-1”（帧下标从 0 开始），并置于起点 0。
    if (!maze->steps().isEmpty()) {
        ui->slider_progress->setMaximum(maze->steps().size() - 1);
        ui->slider_progress->setValue(0);
    }

    ui->widget_maze->setMaze(maze);              // 让主迷宫视图显示这个迷宫
    ui->label_stepInfo->setText("生成完成");     // 提示文字
}

void page_maze_generate::onGenerateAll()
{
    // 一键生成全部四种迷宫
    // 依次用四种算法各生成一个迷宫，存入管理器并刷新对应表格行。
    for (int i = 0; i < 4; ++i) {
        Maze *maze = createMaze(i);
        if (maze) {
            MazeManager::instance()->setMaze(i, maze);
            updateTableRow(i, maze);
        }
    }
    // 显示第一个生成的迷宫，避免悬空指针
    // 从头找到第一个非空迷宫显示出来，找到即 break。
    for (int i = 0; i < 4; ++i) {
        Maze *m = MazeManager::instance()->getMaze(i);
        if (m) { ui->widget_maze->setMaze(m); break; }
    }
    QMessageBox::information(this, "完成", "四种迷宫已全部生成！");  // 完成提示框
}

void page_maze_generate::onViewMaze(int index)
{
    Maze *maze = MazeManager::instance()->getMaze(index);  // 取指定算法迷宫
    if (!maze) {
        // 尚未生成则弹警告并返回。
        QMessageBox::warning(this, "提示", "该迷宫尚未生成，请先生成。");
        return;
    }
    m_currentViewMaze = index;        // 切换当前查看目标
    m_currentStep = -1;               // 回到最终态
    ui->widget_maze->setMaze(maze);            // 绑定要显示的迷宫
    ui->widget_maze->setCurrentStep(-1);       // 告诉视图显示最终完成态（-1）
    ui->label_stepInfo->setText(QString("查看：%1").arg(maze->algorithmName()));

    // 若有步骤，重置滑块范围与起点，为回放做准备。
    if (!maze->steps().isEmpty()) {
        ui->slider_progress->setMaximum(maze->steps().size() - 1);
        ui->slider_progress->setValue(0);
    }
}

void page_maze_generate::onGenMaze(int index)
{
    // 表格内“生成”按钮：为指定算法重新生成迷宫，存库、刷新表格行，再切到查看它。
    Maze *maze = createMaze(index);
    if (!maze) return;
    MazeManager::instance()->setMaze(index, maze);
    updateTableRow(index, maze);
    onViewMaze(index);
}

void page_maze_generate::updateTableRow(int index, Maze *maze)
{
    if (index < 0 || index >= 4 || !maze) return;   // 参数合法性检查
    // 尺寸列显示“n×n”。
    ui->table_mazeList->item(index, 1)->setText(QString("%1×%1").arg(maze->size()));
    // 状态列根据连通性显示“已连接/未连通”。
    ui->table_mazeList->item(index, 2)->setText(
        maze->isConnected() ? "已连接" : "未连通");
}

// ========== 回放控制 ==========

// 回放显示的统一刷新函数：所有步进/滑块/定时器操作最终都调它来更新画面。
void page_maze_generate::updateMazeDisplay()
{
    Maze *maze = MazeManager::instance()->getMaze(m_currentViewMaze);  // 当前查看的迷宫
    if (!maze) return;
    ui->widget_maze->setCurrentStep(m_currentStep);   // 让视图绘制到第 m_currentStep 帧

    // 若当前帧是有效步骤（0 到 步数-1），把该步的文字说明显示到信息标签上。
    if (m_currentStep >= 0 && m_currentStep < maze->steps().size()) {
        ui->label_stepInfo->setText(maze->steps()[m_currentStep].description);
    }
    ui->slider_progress->setValue(m_currentStep);     // 同步滑块位置到当前帧
}

// 回放：跳到第一帧（下标 0）。
void page_maze_generate::onStepFirst()
{
    m_currentStep = 0;
    updateMazeDisplay();
}

// 回放：上一帧。仅当当前帧大于 0 时才回退，防止越过起点。
void page_maze_generate::onStepPrev()
{
    Maze *maze = MazeManager::instance()->getMaze(m_currentViewMaze);
    if (!maze) return;
    if (m_currentStep > 0) {
        --m_currentStep;
        updateMazeDisplay();
    }
}

// 回放：下一帧。仅当当前帧小于末帧（步数-1）时才前进，防止越过终点。
void page_maze_generate::onStepNext()
{
    Maze *maze = MazeManager::instance()->getMaze(m_currentViewMaze);
    if (!maze) return;
    int maxStep = maze->steps().size() - 1;   // 末帧下标
    if (m_currentStep < maxStep) {
        ++m_currentStep;
        updateMazeDisplay();
    }
}

// 回放：直接跳到最后一帧。
void page_maze_generate::onStepLast()
{
    Maze *maze = MazeManager::instance()->getMaze(m_currentViewMaze);
    if (!maze) return;
    m_currentStep = maze->steps().size() - 1;
    updateMazeDisplay();
}

// 滑块被拖动时调用：把当前帧设为滑块值并刷新显示，实现任意帧跳转。
void page_maze_generate::onSliderChanged(int value)
{
    m_currentStep = value;
    updateMazeDisplay();
}

// 自动播放按钮：在“播放中/已停止”两种状态间切换（开关式）。
void page_maze_generate::onAutoPlay()
{
    if (m_playTimer->isActive()) {
        // 正在播放 → 停止定时器，按钮文字复位为“自动播放”。
        m_playTimer->stop();
        ui->btn_autoPlay->setText("▶ 自动播放");
    } else {
        // 已停止 → 启动定时器（每 500ms 触发 onTimerTick），按钮文字改为“暂停”。
        m_playTimer->start();
        ui->btn_autoPlay->setText("⏸ 暂停");
    }
}

// 定时器心跳：每 500ms 被调用一次，负责把回放推进一帧。
void page_maze_generate::onTimerTick()
{
    Maze *maze = MazeManager::instance()->getMaze(m_currentViewMaze);
    if (!maze) {
        m_playTimer->stop();   // 迷宫丢失则停止播放
        return;
    }
    int maxStep = maze->steps().size() - 1;
    if (m_currentStep >= maxStep) {
        // 已到末帧：停止定时器并复位按钮文字，播放自然结束。
        m_playTimer->stop();
        ui->btn_autoPlay->setText("▶ 自动播放");
        return;
    }
    ++m_currentStep;        // 前进一帧
    updateMazeDisplay();    // 刷新画面
}

// 页面被隐藏时（例如切换到别的功能页）：停止定时器，避免后台空转与资源浪费。
void page_maze_generate::hideEvent(QHideEvent *event)
{
    m_playTimer->stop();
    QWidget::hideEvent(event);   // 调用基类实现，保持标准隐藏行为
}

// ========== 导出功能 ==========
// 说明：此分节标题之下暂无实现代码（源文件到此结束）。
// 导出相关的槽如已在头文件声明，其函数体尚未在本 .cpp 中给出。
