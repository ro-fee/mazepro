// ============================================================================
// page_play_test.cpp —— “游玩模拟”页面的实现文件
// 实现玩家移动、金币/陷阱处理、战争迷雾、AI自动寻路、BOSS 战对话框等交互逻辑。
// ============================================================================
#include "page_play_test.h"         // 本页面类声明
#include "ui_page_play_test.h"      // .ui 生成的界面类
#include <QMessageBox>            // 提示/询问对话框
#include <QQueue>               // 队列容器（本文件包含，备用）
#include <QVBoxLayout>         // 垂直布局
#include <QHBoxLayout>       // 水平布局
#include <QLabel>          // 标签控件
#include <QPushButton>   // 按钮控件
#include <QDialogButtonBox> // 对话框标准按钮盒
#include <QShowEvent>    // 显示事件
#include <QKeyEvent>    // 键盘事件（WASD 移动）

// ========== 构造与析构 ==========

// 构造函数：初始化玩家状态并创建两个定时器。
page_play_test::page_play_test(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::page_play_test)
    , m_playerRow(0)               // 玩家初始行
    , m_playerCol(0)               // 玩家初始列
    , m_playerHP(50)               // 玩家初始生命值 50
    , m_playerCoins(0)             // 初始金币 0
    , m_steps(0)                   // 已走步数 0
    , m_aiStepIdx(0)               // AI 路径当前步索引 0
    , m_gameMaze(nullptr)          // 当前游戏迷宫指针，初始为空
    , m_savedGeneration(-1)        // 备份迷宫的代数，-1 表示还没备份
{
    ui->setupUi(this);
    // AI自动移动定时器，每500ms走一步
    m_aiTimer = new QTimer(this);
    m_aiTimer->setInterval(500);
    // 全图显示定时器，3秒后恢复迷雾
    m_fogShowTimer = new QTimer(this);
    m_fogShowTimer->setSingleShot(true);   // 单次触发：start 后只响一次
    m_fogShowTimer->setInterval(3000);     // 3 秒
    setupConnections();
}

// 析构函数：释放界面对象（两个定时器父对象是 this，会自动回收）。
page_play_test::~page_play_test()
{
    delete ui;
}

// ========== 信号槽连接 ==========

// 建立所有信号槽连接，并动态创建“重新开始”按钮。
void page_play_test::setupConnections()
{
    // 返回按钮：停止AI，返回首页
    connect(ui->btn_back, &QPushButton::clicked, this, [this]() {
        m_aiTimer->stop();          // 离开前先停掉 AI 定时器，避免后台还在动
        emit navigateTo(0);         // 请求切回首页
    });

    // 方向移动按钮（分别对应上下左右）
    connect(ui->btn_moveUp, &QPushButton::clicked, this, &page_play_test::onMoveUp);
    connect(ui->btn_moveDown, &QPushButton::clicked, this, &page_play_test::onMoveDown);
    connect(ui->btn_moveLeft, &QPushButton::clicked, this, &page_play_test::onMoveLeft);
    connect(ui->btn_moveRight, &QPushButton::clicked, this, &page_play_test::onMoveRight);

    // 战争迷雾与显示全图
    connect(ui->btn_fogToggle, &QPushButton::clicked, this, &page_play_test::onFogToggle);
    connect(ui->btn_showAll, &QPushButton::clicked, this, &page_play_test::onShowAll);

    // AI自动按钮（仅保留资源最优路径，已移除最短路径按钮）
    connect(ui->btn_aiAuto, &QPushButton::clicked, this, &page_play_test::onAIAuto);
    connect(m_aiTimer, &QTimer::timeout, this, &page_play_test::onAITimerTick);  // 定时器触发即走一步

    // 全图显示定时器：3秒后自动恢复迷雾状态
    connect(m_fogShowTimer, &QTimer::timeout, this, [this]() {
        bool fogOn = ui->btn_fogToggle->isChecked();      // 读取迷雾开关的当前勾选状态
        ui->widget_gameMaze->setFogMode(fogOn);           // 恢复到该状态（原来开就恢复开）
        ui->text_eventLog->append(fogOn ? "战争迷雾已恢复" : "全图显示结束");  // 记录日志
    });

    // 重新开始按钮：在代码里动态创建并加入控制列布局（.ui 中没有预置）
    QPushButton *btnRestart = new QPushButton("重新开始", this);
    btnRestart->setMinimumSize(130, 35);                  // 设定最小尺寸
    connect(btnRestart, &QPushButton::clicked, this, &page_play_test::onRestart);
    ui->controlCol->addWidget(btnRestart);                // 添加到界面的控制列
}

// ========== 游戏初始化 ==========

// 初始化/重置一局游戏：选迷宫、清除上次痕迹、把玩家放回起点、预计算AI路径。
void page_play_test::initGame()
{
    // 获取最优迷宫（在对比页面选定的）或第一个可用迷宫
    Maze *maze = MazeManager::instance()->getBestMaze();
    if (!maze) {
        for (int i = 0; i < 4; ++i) {              // 没有最优迷宫时依次尝试 0~3 号
            maze = MazeManager::instance()->getMaze(i);
            if (maze) break;                        // 找到第一个非空即用
        }
    }
    if (!maze) {                                    // 一个迷宫都没有
        ui->text_eventLog->append("请先在迷宫生成页面生成迷宫！");
        return;
    }

    // 如果迷宫代数未变，恢复原始格子状态（清除之前游玩时收集的金币/陷阱）
    int gen = MazeManager::instance()->mazeGeneration();
    if (!m_originalGrid.isEmpty() && m_originalGrid.size() == maze->size()
        && gen == m_savedGeneration) {              // 备份有效且迷宫没被重新生成
        int n = maze->size();
        for (int r = 0; r < n; ++r)                 // 逐格把被改动过的还原
            for (int c = 0; c < n; ++c)
                if (maze->grid()[r][c] != m_originalGrid[r][c])
                    maze->setCell(r, c, m_originalGrid[r][c]);
    }

    m_gameMaze = maze;                              // 记录当前游戏迷宫
    m_originalGrid = maze->grid();                  // 重新备份原始格子
    m_savedGeneration = gen;                        // 记录对应代数

    // 重置玩家状态：放在起点，满血，无金币
    m_playerRow = maze->startPos().x();             // 起点行
    m_playerCol = maze->startPos().y();             // 起点列
    m_playerHP = 50;
    m_playerCoins = 0;
    m_steps = 0;
    m_aiStepIdx = 0;
    m_aiTimer->stop();                              // 确保 AI 定时器停止

    // 设置迷宫显示
    ui->widget_gameMaze->setMaze(maze);             // 交给绘制控件
    ui->widget_gameMaze->setDrawMode(PlayMode);     // 使用“游玩”绘制模式
    ui->widget_gameMaze->setFogMode(ui->btn_fogToggle->isChecked());  // 按开关设定迷雾
    ui->text_eventLog->clear();                     // 清空事件日志
    ui->text_eventLog->append("游戏开始！使用方向键移动，收集金币，避开陷阱，到达终点！");

    updateGameDisplay();                            // 刷新位置/金币/步数等显示

    // 使用树形DP预计算最优资源收集路径
    // 金币价值=50，陷阱价值=-30
    DPResult dp = calculateOptimalPath(maze, 50, -30);
    m_aiPath = dp.optimalPath;                      // 缓存这条最优路径，供 AI 自动模式使用

    // 显示DP计算结果（最优资源总值与路径长度）
    ui->text_eventLog->append(
        QString("【DP分析】最优资源总值：%1，路径长度：%2步")
            .arg(dp.maxValue).arg(dp.optimalPath.size()));
}

// ========== 移动与碰撞检测 ==========

// 判断 (row,col) 是否可通行：越界或墙壁都不可走，其余格子都可走。
bool page_play_test::isWalkable(int row, int col) const
{
    if (!m_gameMaze) return false;                  // 没有迷宫时一律不可走
    // 边界检查：行列都必须落在 [0, size) 范围内
    if (row < 0 || row >= m_gameMaze->size() || col < 0 || col >= m_gameMaze->size())
        return false;
    auto grid = m_gameMaze->grid();
    return grid[row][col] != Wall;  // 只有墙壁不可通行
}

// 玩家移动 (dr,dc)：dr/dc 为行列增量。做碰撞检测并处理踩到的格子。
void page_play_test::movePlayer(int dr, int dc)
{
    if (!m_gameMaze) return;                        // 无迷宫直接返回

    int nr = m_playerRow + dr;                      // 目标行
    int nc = m_playerCol + dc;                      // 目标列

    // 碰撞检测：墙壁不可通行
    if (!isWalkable(nr, nc)) {
        ui->text_eventLog->append("前方是墙壁，无法通行！");
        return;                                     // 撞墙则不移动
    }

    m_playerRow = nr;                               // 更新玩家位置
    m_playerCol = nc;
    ++m_steps;                                      // 步数 +1

    auto grid = m_gameMaze->grid();
    CellType cell = grid[nr][nc];                   // 目标格子的类型

    // 根据踩中的格子类型执行不同逻辑
    if (cell == Coin) {
        // 收集金币：+50，将格子变为普通路径（避免重复拾取）
        m_playerCoins += 50;
        m_gameMaze->setCell(nr, nc, Path);
        ui->text_eventLog->append(QString("拾取金币！+50 (总金币: %1)").arg(m_playerCoins));
    } else if (cell == Trap) {
        // 踩中陷阱：-30金币，将格子变为普通路径（避免重复触发）
        m_playerCoins -= 30;
        m_gameMaze->setCell(nr, nc, Path);
        ui->text_eventLog->append(QString("踩中陷阱！-30金币 (剩余金币: %1)").arg(m_playerCoins));
    } else if (cell == Path) {
        ui->text_eventLog->append(QString("移动到 (%1, %2)").arg(nr).arg(nc));  // 普通路径只记录移动
    } else if (cell == End || cell == Boss) {
        // 到达终点，触发BOSS战
        ui->text_eventLog->append("到达终点！准备迎战BOSS！");
        updateGameDisplay();                        // 先刷新显示（让玩家出现在终点）
        enterBossFight();                           // 进入 BOSS 战
        return;                                     // 提前返回，避免下面再刷新一次
    }

    updateGameDisplay();                            // 普通移动后刷新界面
}

// ========== 玩家操作接口 ==========
// 四个方向按钮/按键最终都归结到 movePlayer，用不同的 (dr,dc) 表示方向。

void page_play_test::onMoveUp()    { movePlayer(-1, 0); }  // 上：行 -1
void page_play_test::onMoveDown()  { movePlayer(1, 0); }   // 下：行 +1
void page_play_test::onMoveLeft()  { movePlayer(0, -1); }  // 左：列 -1
void page_play_test::onMoveRight() { movePlayer(0, 1); }   // 右：列 +1

// ========== 战争迷雾控制 ==========

// 切换战争迷雾开关：根据按钮勾选状态开启或关闭迷雾。
void page_play_test::onFogToggle()
{
    bool fogOn = ui->btn_fogToggle->isChecked();    // 按钮是否处于勾选（开启）状态
    ui->widget_gameMaze->setFogMode(fogOn);         // 同步到绘制控件
    ui->text_eventLog->append(fogOn ? "战争迷雾已开启" : "战争迷雾已关闭");
}

// 临时显示全图：立即关闭迷雾，启动 3 秒单次定时器，到时由其回调恢复迷雾。
void page_play_test::onShowAll()
{
    // 临时关闭迷雾，3秒后自动恢复
    ui->widget_gameMaze->setFogMode(false);
    ui->text_eventLog->append("全图显示3秒...");
    m_fogShowTimer->start();                        // 启动 3 秒计时（单次触发）
}

// ========== AI自动模式（资源最优路径） ==========

// AI 自动模式开关：正在跑就停止；否则（必要时先重置）启动自动沿最优路径行走。
void page_play_test::onAIAuto()
{
    // 如果AI正在运行，则停止
    if (m_aiTimer->isActive()) {
        m_aiTimer->stop();
        ui->btn_aiAuto->setText("AI自动走最优路径");   // 按钮文字复位
        return;
    }
    if (!m_gameMaze) return;

    // 如果玩家已移动（不在起点），先重置游戏状态再执行AI
    if (m_playerRow != m_gameMaze->startPos().x() ||
        m_playerCol != m_gameMaze->startPos().y()) {
        // 恢复原始迷宫格子（还原被玩家踩掉的金币/陷阱）
        int n = m_gameMaze->size();
        for (int r = 0; r < n; ++r)
            for (int c = 0; c < n; ++c)
                if (m_gameMaze->grid()[r][c] != m_originalGrid[r][c])
                    m_gameMaze->setCell(r, c, m_originalGrid[r][c]);
        // 重置玩家位置与状态
        m_playerRow = m_gameMaze->startPos().x();
        m_playerCol = m_gameMaze->startPos().y();
        m_playerHP = 50;
        m_playerCoins = 0;
        m_steps = 0;
    }

    // 重新计算最优路径（考虑当前迷宫状态）
    // 如果迷宫未变化，使用initGame中预计算的路径（m_aiPath 已有则不重算）
    if (m_aiPath.isEmpty()) {
        DPResult dp = calculateOptimalPath(m_gameMaze, 50, -30);
        m_aiPath = dp.optimalPath;
    }

    if (m_aiPath.size() < 2) {                      // 路径少于 2 个点表示无有效可走路径
        ui->text_eventLog->append("AI无法找到有效路径");
        return;
    }

    // 启动AI自动移动
    m_aiStepIdx = 0;                                // 从路径起点开始
    m_aiTimer->start();                             // 启动 500ms 定时器
    ui->btn_aiAuto->setText("⏸ 停止AI");            // 按钮变为“停止”

    // 统计路径上的金币和陷阱数量（用于日志预告）
    auto grid = m_gameMaze->grid();
    int coinCount = 0, trapCount = 0;
    for (auto &p : m_aiPath) {
        if (grid[p.x()][p.y()] == Coin) ++coinCount;
        if (grid[p.x()][p.y()] == Trap) ++trapCount;
    }
    ui->text_eventLog->append(
        QString("AI资源最优模式启动，共%1步，预计收集%2金币，触发%3陷阱")
            .arg(m_aiPath.size()).arg(coinCount).arg(trapCount));

    updateGameDisplay();
}

// AI 定时器回调：每 500ms 沿路径前进一格。
void page_play_test::onAITimerTick()
{
    // 逐步执行AI路径：m_aiPath[0]是起点，从索引1开始移动
    if (m_aiStepIdx + 1 < m_aiPath.size()) {
        ++m_aiStepIdx;                              // 前进到下一个路径点
        QPoint target = m_aiPath[m_aiStepIdx];      // 目标格子
        int dr = target.x() - m_playerRow;          // 相对当前位置的行增量
        int dc = target.y() - m_playerCol;          // 列增量
        // 确保每次只移动一步（相邻格子）：曼哈顿距离为 1 才移动
        if (qAbs(dr) + qAbs(dc) == 1)
            movePlayer(dr, dc);
    } else {
        // 路径执行完毕
        m_aiTimer->stop();
        ui->btn_aiAuto->setText("AI自动走最优路径");
        ui->text_eventLog->append("AI路径完成");
    }
}

// ========== 重新开始 ==========

// 重新开始：停止 AI，复位按钮文字，再走一遍 initGame。
void page_play_test::onRestart()
{
    m_aiTimer->stop();
    ui->btn_aiAuto->setText("AI自动走最优路径");
    initGame();
}

// ========== 界面更新 ==========

// 把玩家位置、金币、步数等同步到界面控件。
void page_play_test::updateGameDisplay()
{
    ui->widget_gameMaze->setPlayerPos(m_playerRow, m_playerCol);  // 告诉绘制控件玩家在哪
    ui->label_position->setText(QString("位置：(%1, %2)").arg(m_playerRow).arg(m_playerCol));
    ui->label_hp->setVisible(false);  // 生命值仅在BOSS战中显示，游走阶段隐藏
    ui->label_coins->setText(QString("金币: %1").arg(m_playerCoins));
    ui->label_steps->setText(QString("步数: %1").arg(m_steps));
}

// ========== BOSS战流程 ==========

// 进入 BOSS 战入口（当前直接转到显示对话框）。
void page_play_test::enterBossFight()
{
    showBattleDialog();
}

// 弹出 BOSS 战对话框：在对话框里放一个 BossBattleWidget，接线胜/负/结束信号并阻塞运行。
void page_play_test::showBattleDialog()
{
    // 保存AI状态，暂停AI（战斗结束后可据此恢复）
    bool wasAI = m_aiTimer->isActive();
    m_aiTimer->stop();

    QDialog dlg;                        // 局部模态对话框（生命周期到函数结束）
    dlg.setWindowTitle("BOSS战");
    dlg.resize(600, 700);

    QVBoxLayout *layout = new QVBoxLayout(&dlg);  // 对话框内的垂直布局

    m_bossWidget = new BossBattleWidget(&dlg);    // 战斗控件，父对象是对话框
    BossConfig config = MazeManager::instance()->getBossConfig();  // 取全局 BOSS 配置
    // 如果没有配置BOSS，使用默认设置（保证总能开战）
    if (config.name.isEmpty()) {
        config.name = "终点守卫者";
        config.hp = 100;
        config.bossAttackDmg = 5;
        // 默认四个技能，结构为 {名称, 伤害, 冷却}
        Skill s1 = {"技能1", 8, 4};
        Skill s2 = {"技能2", 2, 0};
        Skill s3 = {"技能3", 4, 2};
        Skill s4 = {"技能4", 6, 3};
        config.skills = {s1, s2, s3, s4};
    }
    m_bossWidget->setBossConfig(config);          // 应用配置
    m_bossWidget->setPlayerCoins(m_playerCoins);  // 把玩家当前金币带入战斗
    m_bossWidget->startBattle();                  // 开始战斗
    layout->addWidget(m_bossWidget);              // 放入布局

    bool restartNeeded = false;                   // 标记：战斗结束后是否需要重开一局

    // 战斗胜利：显示结果，需要重新开始
    // 这些 lambda 用 [&] 按引用捕获，能读写外层的 dlg、restartNeeded 等变量。
    connect(m_bossWidget, &BossBattleWidget::battleWon, this, [&](int coins, int rounds) {
        m_playerCoins = coins;                    // 同步战斗后剩余金币
        QMessageBox::information(&dlg, "胜利",
            QString("胜利！通关！剩余金币：%1，消耗回合：%2").arg(coins).arg(rounds));
        restartNeeded = true;                     // 通关后重开一局
        dlg.accept();                             // 关闭对话框（接受）
    });

    // 战斗失败：可选择花费金币复活或放弃
    connect(m_bossWidget, &BossBattleWidget::battleLost, this, [&](int coins, int cost) {
        // 弹“是否复活”的确认框，附带剩余金币与复活费用
        QMessageBox::StandardButton btn = QMessageBox::question(&dlg, "战斗失败",
            QString("你被击败了，剩余金币：%1，复活费用：%2，是否消耗金币复活？")
                .arg(coins).arg(cost),
            QMessageBox::Yes | QMessageBox::No);
        if (btn == QMessageBox::Yes) {            // 选择复活
            m_playerCoins = coins - cost;         // 扣除复活费用
            m_bossWidget->setPlayerCoins(m_playerCoins);  // 更新战斗控件金币
            m_bossWidget->reviveBattle();         // 复活，继续战斗
        } else {                                  // 选择放弃
            restartNeeded = true;
            dlg.reject();                         // 关闭对话框（拒绝）
        }
    });

    // 游戏结束（金币不足无法复活等）
    connect(m_bossWidget, &BossBattleWidget::gameOver, this, [&](const QString &reason) {
        QMessageBox::critical(&dlg, "GAME OVER", reason);  // 显示结束原因
        restartNeeded = true;
        dlg.reject();
    });

    dlg.exec();                                   // 以模态方式运行对话框，阻塞直到它关闭
    m_bossWidget = nullptr;                        // 对话框销毁后清空指针（控件随 dlg 一起释放）

    // 根据战斗结果决定是否重新开始
    if (restartNeeded) {
        initGame();                               // 需要重开：重置整局
    } else if (wasAI) {
        // 如果之前AI在运行，恢复AI（例如复活后继续自动跑）
        m_aiTimer->start();
        ui->btn_aiAuto->setText("⏸ 停止AI");
    }
}

// ========== 事件处理 ==========

// 页面显示时：开始新游戏并抢占键盘焦点，使 WASD 能被本控件接收。
void page_play_test::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);      // 先执行基类默认显示逻辑
    initGame();
    setFocus();  // 确保键盘事件能被接收
}

// 页面隐藏时：停掉所有定时器，避免在后台继续运行。
void page_play_test::hideEvent(QHideEvent *event)
{
    // 页面隐藏时停止所有定时器
    m_aiTimer->stop();
    m_fogShowTimer->stop();
    QWidget::hideEvent(event);      // 再执行基类默认隐藏逻辑
}

// 键盘事件：把 WASD 映射到四个方向移动，其它按键交回基类处理。
void page_play_test::keyPressEvent(QKeyEvent *event)
{
    // WASD键盘映射
    switch (event->key()) {
    case Qt::Key_W: onMoveUp();    break;   // W 上
    case Qt::Key_S: onMoveDown();  break;   // S 下
    case Qt::Key_A: onMoveLeft();  break;   // A 左
    case Qt::Key_D: onMoveRight(); break;   // D 右
    default: QWidget::keyPressEvent(event); return;  // 非 WASD：交给基类并返回
    }
}
