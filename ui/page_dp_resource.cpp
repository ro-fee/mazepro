// ============================================================================
// page_dp_resource.cpp —— “动态规划资源收集”页面的实现文件
// 与 page_dp_resource.h 配套，负责运行树形DP、演示路径、导出结果等具体逻辑。
// ============================================================================
#include "page_dp_resource.h"       // 本页面的类声明
#include "ui_page_dp_resource.h"    // 由 .ui 文件自动生成的界面类（含所有控件成员）
#include <QMessageBox>              // 弹出提示框
#include <QClipboard>              // 系统剪贴板（复制路径用）
#include <QShowEvent>             // 显示事件
#include <QApplication>          // 通过 QApplication::clipboard() 拿到剪贴板
#include <QFile>                // 文件读写（导出 JSON）
#include <QJsonDocument>       // JSON 文档对象（序列化）
#include <QJsonObject>        // JSON 对象（键值对）
#include <QJsonArray>       // JSON 数组

// ========== 构造与析构 ==========

// 构造函数：使用“成员初始化列表”给各成员设定初值。
page_dp_resource::page_dp_resource(QWidget *parent)
    : QWidget(parent)               // 先调用基类 QWidget 的构造函数
    , ui(new Ui::page_dp_resource)  // 创建界面对象
    , m_dpStep(-1)                  // 演示步骤初始化为 -1，表示“尚未计算”
    , m_dpViewMaze(-1)              // 当前查看的迷宫索引，-1 表示还没选定
    , m_savedGeneration(-1)         // 备份迷宫时的代数，-1 表示还没有备份
{
    ui->setupUi(this);              // 把 .ui 中定义的控件真正创建并布局到本窗口上
    // 动态规划演示定时器，每300ms走一步
    m_dpTimer = new QTimer(this);   // 以 this 为父对象创建定时器（父对象销毁时自动释放它）
    m_dpTimer->setInterval(300);    // 设置触发间隔为 300 毫秒
    setupConnections();             // 建立所有按钮与槽函数的连接
}

// 析构函数：释放界面对象。m_dpTimer 因父对象是 this，会被 Qt 自动回收。
page_dp_resource::~page_dp_resource()
{
    delete ui;                      // 释放 setupUi 创建的界面资源
}

// ========== 信号槽连接 ==========

// 集中建立所有信号槽连接。connect(发送者, 信号, 接收者, 处理函数)：
// 当“发送者”发出“信号”时，就会调用“接收者”上的“处理函数”。
void page_dp_resource::setupConnections()
{
    // 返回按钮：点击后用 lambda 直接发出 navigateTo(0) 信号请求回到首页
    connect(ui->btn_back, &QPushButton::clicked, this, [this]() { emit navigateTo(0); });
    connect(ui->btn_runDP, &QPushButton::clicked, this, &page_dp_resource::onRunDP);          // 运行DP
    connect(ui->btn_stepDP, &QPushButton::clicked, this, &page_dp_resource::onStepDP);         // 单步
    connect(ui->btn_autoDP, &QPushButton::clicked, this, &page_dp_resource::onAutoDP);         // 自动演示/暂停
    connect(ui->btn_dpStepFirst, &QPushButton::clicked, this, &page_dp_resource::onDPStepFirst); // 首步
    connect(ui->btn_dpStepPrev, &QPushButton::clicked, this, &page_dp_resource::onDPStepPrev);   // 上一步
    connect(ui->btn_dpStepNext, &QPushButton::clicked, this, &page_dp_resource::onDPStepNext);   // 下一步
    connect(ui->btn_dpStepLast, &QPushButton::clicked, this, &page_dp_resource::onDPStepLast);   // 末步
    connect(ui->btn_copyPath, &QPushButton::clicked, this, &page_dp_resource::onCopyPath);       // 复制路径
    connect(ui->btn_exportAnswer, &QPushButton::clicked, this, &page_dp_resource::onExportAnswer); // 导出JSON
    // 定时器超时信号连接到 onTimerTick：自动演示时每 300ms 触发一次
    connect(m_dpTimer, &QTimer::timeout, this, &page_dp_resource::onTimerTick);
}

// ========== 页面刷新 ==========

// 页面刷新：选定要显示的迷宫，并把上一次的计算结果显示全部清空。
// 每次页面被显示(showEvent)时都会调用。
void page_dp_resource::refresh()
{
    // 优先加载最优迷宫，否则加载第一个可用的迷宫
    Maze *maze = MazeManager::instance()->getBestMaze();  // 尝试取“对比页面选出的最优迷宫”
    if (!maze) {                                          // 若没有最优迷宫
        for (int i = 0; i < 4; ++i) {                     // 依次尝试 0~3 号迷宫槽位
            maze = MazeManager::instance()->getMaze(i);
            if (maze) { m_dpViewMaze = i; break; }        // 找到第一个非空的就用它并记录索引
        }
    } else {
        // 有最优迷宫时，记录它在管理器中的索引
        m_dpViewMaze = MazeManager::instance()->bestMazeIndex();
    }

    if (maze) {                                           // 确实拿到了迷宫才继续更新界面
        // 顶部标签显示当前迷宫的算法名与尺寸（%2×%2 表示同一个尺寸值用两次，如 15×15）
        ui->label_currentMaze->setText(
            QString("当前迷宫：%1 - %2×%2")
                .arg(maze->algorithmName()).arg(maze->size()));
        ui->widget_dpMaze->setMaze(maze);                 // 把迷宫交给绘制控件
        ui->widget_dpMaze->setDPMode(true);               // 开启DP绘制模式（会显示DP数值等）
        ui->widget_dpMaze->setDPValues({});               // 清空DP数值表（传空的 {}）
        ui->widget_dpMaze->setOptimalPath({});            // 清空最优路径高亮
        // 重置显示：把各结果标签复位为占位符“--”
        ui->label_dpResult->setText("最优资源总值：--");
        ui->label_coinCount->setText("收集金币数：--");
        ui->label_trapCount->setText("踩中陷阱数：--");
        ui->label_optimalPath->setText("最优路径：--");
        ui->label_pathLength->setText("路径长度：--");
        ui->label_dpStepInfo->setText("请点击计算");
        m_currentResult = DPResult();                     // 用默认构造的空结果覆盖旧结果
        m_dpStep = -1;                                    // 演示步骤复位为“未开始”
    }
}

// ========== 运行动态规划 ==========

// 点击“运行动态规划”按钮的处理：准备迷宫 -> 运行DP -> 展示结果。
void page_dp_resource::onRunDP()
{
    Maze *maze = MazeManager::instance()->getMaze(m_dpViewMaze);  // 取当前索引对应的迷宫
    if (!maze) {                                                  // 若该索引没有迷宫
        Maze *best = MazeManager::instance()->getBestMaze();      // 退而求其次取最优迷宫
        if (!best) {                                              // 连最优迷宫也没有
            QMessageBox::warning(this, "提示", "请先在迷宫生成页面生成迷宫。");  // 提示用户先生成
            return;                                               // 直接返回，不继续计算
        }
        maze = best;
        m_dpViewMaze = MazeManager::instance()->bestMazeIndex();  // 更新为最优迷宫的索引
    }

    // 如果迷宫代数未变，恢复原始格子（清除之前的DP标记）
    // “代数(generation)”是迷宫每次被重新生成时递增的计数器，用来判断迷宫是否变过。
    int gen = MazeManager::instance()->mazeGeneration();
    if (!m_originalGrid.isEmpty() && m_originalGrid.size() == maze->size()
        && gen == m_savedGeneration) {                            // 备份非空、尺寸一致、且迷宫未重生
        int n = maze->size();
        for (int r = 0; r < n; ++r)                               // 逐格比较当前迷宫与备份
            for (int c = 0; c < n; ++c)
                if (maze->grid()[r][c] != m_originalGrid[r][c])   // 只有被改动过的格子
                    maze->setCell(r, c, m_originalGrid[r][c]);    // 才恢复成原始状态
    }
    m_originalGrid = maze->grid();                                // 重新备份（此刻的）原始格子
    m_savedGeneration = gen;                                      // 记录本次备份对应的代数

    // 获取界面设置的金币价值和陷阱价值（来自两个数值输入框 spinbox）
    int coinVal = ui->spin_coinValue->value();
    int trapVal = ui->spin_trapValue->value();

    // 调用树形动态规划算法计算最优资源收集路径
    // 返回的 DPResult 里包含：最大价值 maxValue、最优路径 optimalPath、DP价值表 dpTable。
    m_currentResult = calculateOptimalPath(maze, coinVal, trapVal);
    MazeManager::instance()->setDPResult(m_currentResult);        // 把结果存到全局管理器供其它页面用
    emit MazeManager::instance()->dpCompleted();                 // 发出“DP计算完成”信号通知其它模块

    // 更新迷宫控件显示：把 DP 数值表与最优路径交给绘制控件渲染
    ui->widget_dpMaze->setDPMode(true);
    ui->widget_dpMaze->setDPValues(m_currentResult.dpTable);
    ui->widget_dpMaze->setOptimalPath(m_currentResult.optimalPath);

    displayResult();                                             // 把文字结果填充到各标签与表格
    m_dpStep = m_currentResult.optimalPath.size() - 1;           // 演示指针直接置于最后一步（显示完整路径）
    ui->label_dpStepInfo->setText("计算完成");
}

// ========== 结果展示 ==========

// 把最近一次 DP 计算结果 m_currentResult 渲染到界面上的各个标签与表格。
void page_dp_resource::displayResult()
{
    // 检查结果有效性：maxValue 是一个极小的负数(<= -999999)时代表“终点不可达”。
    if (m_currentResult.maxValue <= -999999) {
        ui->label_dpResult->setText("最优资源总值：不可达");
        ui->label_coinCount->setText("收集金币数：-");
        ui->label_trapCount->setText("踩中陷阱数：-");
        ui->label_optimalPath->setText("最优路径：无（无法到达终点）");
        ui->label_pathLength->setText("路径长度：0");
        return;                                               // 无效结果，展示占位信息后返回
    }

    // 显示最优资源总值
    ui->label_dpResult->setText(
        QString("最优资源总值：%1").arg(m_currentResult.maxValue));

    // 统计路径上的金币和陷阱数量（不包含起点和终点）
    int coins = 0, traps = 0;                                 // 分别累计金币格、陷阱格个数
    int pathSize = m_currentResult.optimalPath.size();        // 完整路径的节点数（含起点终点）
    Maze *maze = MazeManager::instance()->getMaze(m_dpViewMaze);
    if (maze) {
        auto grid = maze->grid();                             // 取迷宫二维格子数据
        // 跳过起点(索引0)和终点(索引size-1)，只统计中间经过的格子
        for (int i = 1; i < pathSize - 1; ++i) {
            QPoint p = m_currentResult.optimalPath[i];        // 第 i 个路径点，x() 为行，y() 为列
            if (grid[p.x()][p.y()] == Coin) ++coins;          // 是金币格则计数
            if (grid[p.x()][p.y()] == Trap) ++traps;          // 是陷阱格则计数
        }
    }
    ui->label_coinCount->setText(QString("收集金币数：%1").arg(coins));
    ui->label_trapCount->setText(QString("踩中陷阱数：%1").arg(traps));

    // 显示最优路径（不包含起点和终点），拼成 "(r,c)→(r,c)→..." 形式的字符串
    QString pathStr;
    int displayCount = 0;                                     // 统计中间节点个数（即路径长度）
    // 跳过起点(索引0)和终点(索引size-1)
    for (int i = 1; i < pathSize - 1; ++i) {
        QPoint p = m_currentResult.optimalPath[i];
        pathStr += QString("(%1,%2)→").arg(p.x()).arg(p.y()); // 追加一个坐标并带上箭头
        ++displayCount;
    }
    if (pathStr.endsWith("→"))
        pathStr.chop(1);  // 去掉末尾的箭头（chop(1) 删除字符串最后 1 个字符）
    if (pathStr.isEmpty())
        pathStr = "（无中间节点，起点直达终点）";               // 没有中间点时给出友好文案
    ui->label_optimalPath->setText(
        QString("最优路径：%1").arg(pathStr));

    // 显示路径长度（不包含起点和终点）
    ui->label_pathLength->setText(
        QString("路径长度（不含起终点）：%1步").arg(displayCount));

    // 更新DP表显示（展示每个格子的最优子树价值），dpTable 是 n×n 的二维数组
    if (!m_currentResult.dpTable.isEmpty()) {
        int n = m_currentResult.dpTable.size();               // 迷宫边长（表格行列数）
        ui->table_dp->setRowCount(n);                         // 设置表格行数
        ui->table_dp->setColumnCount(n);                      // 设置表格列数
        for (int r = 0; r < n; ++r) {
            for (int c = 0; c < n; ++c) {
                int val = m_currentResult.dpTable[r][c];      // 取该格子的DP值
                // INT_MIN附近的值(< -9999)代表“不可达”，用 "-" 表示；否则显示数字
                QString txt = (val < -9999) ? "-" : QString::number(val);
                ui->table_dp->setItem(r, c, new QTableWidgetItem(txt));  // 写入单元格
            }
        }
    }
}

// ========== 单步演示控制 ==========

// 单步演示：未到末尾就前进一格，已到末尾则循环回到起点。
void page_dp_resource::onStepDP()
{
    if (m_dpStep < m_currentResult.optimalPath.size() - 1)
        ++m_dpStep;                 // 还没到最后一步，前进一步
    else
        m_dpStep = 0;  // 循环回到起点
    updateDisplay(m_dpStep);        // 刷新高亮与信息
}

// 跳到第一步（起点）。
void page_dp_resource::onDPStepFirst()
{
    m_dpStep = 0;
    updateDisplay(m_dpStep);
}

// 跳到上一步（若已在起点则保持不动）。
void page_dp_resource::onDPStepPrev()
{
    if (m_dpStep > 0)
        --m_dpStep;
    updateDisplay(m_dpStep);
}

// 跳到下一步（若已在末尾则保持不动，注意与 onStepDP 的循环行为不同）。
void page_dp_resource::onDPStepNext()
{
    if (m_dpStep < m_currentResult.optimalPath.size() - 1)
        ++m_dpStep;
    updateDisplay(m_dpStep);
}

// 跳到最后一步（终点）。
void page_dp_resource::onDPStepLast()
{
    m_dpStep = m_currentResult.optimalPath.size() - 1;
    updateDisplay(m_dpStep);
}

// ========== 自动演示控制 ==========

// 切换“自动演示 / 暂停”：按钮既是开始也是停止（依据定时器当前是否在运行）。
void page_dp_resource::onAutoDP()
{
    if (m_dpTimer->isActive()) {        // 定时器正在运行 -> 说明当前是播放中，点击即暂停
        m_dpTimer->stop();
        ui->btn_autoDP->setText("自动演示");   // 按钮文字改回“自动演示”
    } else {                            // 定时器未运行 -> 开始播放
        m_dpStep = 0;                   // 从第一步开始
        m_dpTimer->start();             // 启动定时器（每 300ms 触发 onTimerTick）
        ui->btn_autoDP->setText("⏸ 暂停");     // 按钮文字改为“暂停”
    }
}

// 自动播放定时器的回调：每次触发把演示指针前进一格，到末尾自动停止。
void page_dp_resource::onTimerTick()
{
    // 自动演示：每300ms前进一格
    if (m_dpStep < m_currentResult.optimalPath.size() - 1) {
        ++m_dpStep;
        updateDisplay(m_dpStep);
    } else {
        // 演示完毕，停止定时器
        m_dpTimer->stop();
        ui->btn_autoDP->setText("自动演示");
    }
}

// ========== 显示更新 ==========

// 把演示更新到“第 step 步”：高亮该格、显示步骤信息、同步进度条。
void page_dp_resource::updateDisplay(int step)
{
    // 越界保护：step 不在 [0, 路径长度) 范围内则不处理
    if (step < 0 || step >= m_currentResult.optimalPath.size()) return;
    QPoint p = m_currentResult.optimalPath[step];         // 当前步对应的格子坐标
    ui->widget_dpMaze->setHighlightCell(p.x(), p.y());    // 在绘制控件上高亮该格
    // 步骤信息形如 “步骤 3/10: dp[2][5]=120”
    ui->label_dpStepInfo->setText(
        QString("步骤 %1/%2: dp[%3][%4]=%5")
            .arg(step + 1).arg(m_currentResult.optimalPath.size())  // 步号从 1 开始 / 总步数
            .arg(p.x()).arg(p.y())                                  // 行、列
            .arg(m_currentResult.dpTable[p.x()][p.y()]));           // 该格的DP值

    // 更新进度条：把 step 按比例映射到进度条的 [0, maximum] 范围
    if (ui->slider_dpProgress->maximum() > 0 && m_currentResult.optimalPath.size() > 1)
        ui->slider_dpProgress->setValue(
            step * ui->slider_dpProgress->maximum() / (m_currentResult.optimalPath.size() - 1));
}

// ========== 导出功能 ==========

// 把最优路径的中间节点拼成文本复制到系统剪贴板。
void page_dp_resource::onCopyPath()
{
    // 复制路径到剪贴板（不包含起点和终点）
    QString pathStr;
    int pathSize = m_currentResult.optimalPath.size();
    for (int i = 1; i < pathSize - 1; ++i) {              // 跳过起点终点
        QPoint p = m_currentResult.optimalPath[i];
        pathStr += QString("(%1,%2)").arg(p.x()).arg(p.y());  // 追加 "(行,列)"（此处不带箭头）
    }
    QApplication::clipboard()->setText(pathStr);         // 写入系统剪贴板
    QMessageBox::information(this, "提示", "路径已复制到剪贴板（不含起点和终点）。");
}

// 把 DP 计算结果导出为 dp_result.json 文件（带缩进的可读 JSON）。
void page_dp_resource::onExportAnswer()
{
    // 检查是否已运行过DP计算：maxValue 极小或路径为空都视为“还没算过”。
    // INT_MIN / 2 是一个足够小的阈值，用来识别算法内部表示“不可达”的哨兵值。
    if (m_currentResult.maxValue <= INT_MIN / 2
        || m_currentResult.optimalPath.isEmpty()) {
        QMessageBox::warning(this, "提示",
            "尚未运行动态规划计算，请先点击「运行动态规划」按钮。");
        return;
    }

    // 导出DP计算结果到JSON文件
    QString fileName = "dp_result.json";
    QFile file(fileName);
    // 以“只写 + 文本”模式打开文件；打开失败（如无写权限）则提示并返回
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "导出失败", "无法写入文件。");
        return;
    }

    Maze *maze = MazeManager::instance()->getMaze(m_dpViewMaze);  // 当前迷宫（可能为空）
    int pathSize = m_currentResult.optimalPath.size();
    int coins = 0, traps = 0;                                     // 统计中间路径上的金币/陷阱数
    if (maze) {
        auto grid = maze->grid();
        for (int i = 1; i < pathSize - 1; ++i) {                  // 跳过起点终点
            QPoint p = m_currentResult.optimalPath[i];
            if (grid[p.x()][p.y()] == Coin) ++coins;
            if (grid[p.x()][p.y()] == Trap) ++traps;
        }
    }

    // 构建 JSON 根对象，逐个写入元数据字段
    QJsonObject root;
    root["title"] = "动态规划资源收集路径结果";
    root["algorithm"] = maze ? maze->algorithmName() : "未知";    // 三目运算：迷宫为空则写“未知”
    root["mazeSize"] = maze ? maze->size() : 0;
    root["coinValue"] = ui->spin_coinValue->value();              // 本次使用的金币价值
    root["trapValue"] = ui->spin_trapValue->value();              // 本次使用的陷阱价值
    root["maxValue"] = m_currentResult.maxValue;                  // 最优资源总值
    root["coinsCollected"] = coins;
    root["trapsTriggered"] = traps;
    // 路径长度（不含起终点）：路径点多于 2 个时才有中间节点，否则为 0
    root["pathLengthExcludingStartEnd"] = (pathSize > 2 ? pathSize - 2 : 0);

    // 最优路径（不含起点和终点）：写成 [{row,col}, ...] 数组
    QJsonArray optimalPath;
    for (int i = 1; i < pathSize - 1; ++i) {
        QPoint p = m_currentResult.optimalPath[i];
        QJsonObject pt;
        pt["row"] = p.x();
        pt["col"] = p.y();
        optimalPath.append(pt);
    }
    root["optimalPath"] = optimalPath;

    // 完整路径（含起点和终点）：遍历所有路径点
    QJsonArray fullPath;
    for (auto &p : m_currentResult.optimalPath) {
        QJsonObject pt;
        pt["row"] = p.x();
        pt["col"] = p.y();
        fullPath.append(pt);
    }
    root["fullPath"] = fullPath;

    // DP价值表（每个格子的子树最优价值），导出为二维数组
    if (!m_currentResult.dpTable.isEmpty()) {
        QJsonArray dpTable;
        int n = m_currentResult.dpTable.size();
        for (int r = 0; r < n; ++r) {
            QJsonArray row;
            for (int c = 0; c < n; ++c) {
                int val = m_currentResult.dpTable[r][c];
                if (val < -9999)
                    row.append(QJsonValue::Null);   // 不可达的格子写成 JSON null
                else
                    row.append(val);                // 否则写入具体数值
            }
            dpTable.append(row);
        }
        root["dpTable"] = dpTable;
    }

    // 把 JSON 对象序列化为带缩进的文本并写入文件（Indented 让输出更易读）
    file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    file.close();
    QMessageBox::information(this, "导出成功",
                              QString("已导出到 %1").arg(fileName));
}

// ========== 事件处理 ==========

// 重写 showEvent：每当本页面被显示出来时自动调用，用于刷新迷宫与清空旧结果。
void page_dp_resource::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);      // 先调用基类实现，保证默认显示行为正常
    refresh();                      // 再执行本页面的刷新逻辑
}
