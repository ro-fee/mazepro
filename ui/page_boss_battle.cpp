// ============================================================================
// page_boss_battle.cpp —— “BOSS 战策略计算”页面的实现文件
// 负责：技能表/ BOSS 表的增删、调用分支限界算法求最少回合、展示技能序列、导出JSON。
// ============================================================================
#include "page_boss_battle.h"       // 本页面类声明
#include "ui_page_boss_battle.h"    // .ui 自动生成的界面类
#include "core/maze_manager.h"      // 迷宫/配置全局管理器
#include "core/json_writer.h"       // writeOrderedJson：按指定键顺序写出 JSON
#include <QInputDialog>            // 弹出输入对话框（输入技能名/伤害/血量等）
#include <QMessageBox>            // 提示框
#include <QFile>                // 文件读写
#include <QJsonDocument>       // JSON 文档
#include <QJsonObject>        // JSON 对象
#include <QJsonArray>       // JSON 数组
#include <QTextStream>    // 文本流（配合 writeOrderedJson 写文件）
#include <QSet>          // 集合容器（用于路径去重判断）

// ========== 构造与析构 ==========

// 构造函数：建立界面、连接信号、初始化技能表与 BOSS 表。
page_boss_battle::page_boss_battle(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::page_boss_battle)  // 创建界面对象
{
    ui->setupUi(this);              // 生成并布局界面控件
    setupConnections();             // 连接按钮信号
    refreshSkillTable();            // 初始化技能表（列头 + 4 个默认技能）

    // 初始化 BOSS 表：两列“名称/血量”
    ui->table_bosses->setColumnCount(2);
    ui->table_bosses->setHorizontalHeaderLabels({"名称", "血量"});     // 设置列表头文字
    ui->table_bosses->horizontalHeader()->setStretchLastSection(true); // 最后一列自动拉伸填满
    ui->table_bosses->setColumnWidth(0, 150);                          // 第一列宽度 150 像素
    ui->table_bosses->verticalHeader()->setDefaultSectionSize(30);     // 每行默认高度 30 像素
}

// 析构函数：释放界面对象。
page_boss_battle::~page_boss_battle()
{
    delete ui;
}

// 集中建立按钮与槽函数的连接。
void page_boss_battle::setupConnections()
{
    connect(ui->btn_back, &QPushButton::clicked, this, [this]() { emit navigateTo(0); }); // 返回首页
    connect(ui->btn_addSkill, &QPushButton::clicked, this, &page_boss_battle::onAddSkill);
    connect(ui->btn_deleteSkill, &QPushButton::clicked, this, &page_boss_battle::onDeleteSkill);
    connect(ui->btn_addBoss, &QPushButton::clicked, this, &page_boss_battle::onAddBoss);
    connect(ui->btn_deleteBoss, &QPushButton::clicked, this, &page_boss_battle::onDeleteBoss);
    connect(ui->btn_calculate, &QPushButton::clicked, this, &page_boss_battle::onCalculate);
    connect(ui->btn_exportBoss, &QPushButton::clicked, this, &page_boss_battle::onExportBoss);
}

// ========== 技能管理 ==========

// 从技能表格逐行读取数据，组装成 Skill 结构体列表返回。
QVector<Skill> page_boss_battle::collectSkills()
{
    QVector<Skill> skills;
    for (int row = 0; row < ui->table_skills->rowCount(); ++row) {  // 遍历技能表每一行
        QTableWidgetItem *nameItem = ui->table_skills->item(row, 0);  // 第0列：名称
        QTableWidgetItem *dmgItem = ui->table_skills->item(row, 1);   // 第1列：伤害
        QTableWidgetItem *cdItem = ui->table_skills->item(row, 2);    // 第2列：冷却回合
        if (nameItem && dmgItem && cdItem) {                          // 三个单元格都存在才处理
            Skill s;
            s.name = nameItem->text();            // 名称直接取文本
            s.damage = dmgItem->text().toInt();   // 伤害：文本转整数
            s.cooldown = cdItem->text().toInt();  // 冷却：文本转整数
            skills.append(s);
        }
    }
    return skills;
}

// 添加技能：依次弹窗输入名称、伤害、冷却回合，任一环节取消则中止。
void page_boss_battle::onAddSkill()
{
    bool ok;                                       // 记录每次对话框用户是否点了“确定”
    QString name = QInputDialog::getText(this, "添加技能", "技能名称：",
                                          QLineEdit::Normal, "", &ok);
    if (!ok || name.isEmpty()) return;             // 取消或名称为空则放弃
    // getInt 参数：标题, 提示, 默认值, 最小值, 最大值, 步长, &ok
    int damage = QInputDialog::getInt(this, "添加技能", "伤害值：", 5, 1, 9999, 1, &ok);
    if (!ok) return;                               // 取消则放弃
    int cd = QInputDialog::getInt(this, "添加技能", "冷却回合：", 1, 0, 99, 1, &ok);
    if (!ok) return;

    int row = ui->table_skills->rowCount();        // 新行索引 = 当前行数
    ui->table_skills->insertRow(row);              // 在表尾插入一行
    ui->table_skills->setItem(row, 0, new QTableWidgetItem(name));                    // 写名称
    ui->table_skills->setItem(row, 1, new QTableWidgetItem(QString::number(damage))); // 写伤害
    ui->table_skills->setItem(row, 2, new QTableWidgetItem(QString::number(cd)));     // 写冷却
}

// 删除当前选中的技能行；没有选中(currentRow 返回 -1)时不操作。
void page_boss_battle::onDeleteSkill()
{
    int row = ui->table_skills->currentRow();
    if (row >= 0)
        ui->table_skills->removeRow(row);
}

// ========== BOSS管理 ==========

// 添加 BOSS：弹窗输入血量，名称自动命名为 BOSS_序号。
void page_boss_battle::onAddBoss()
{
    bool ok;
    int hp = QInputDialog::getInt(this, "添加BOSS", "血量：", 100, 1, 9999, 1, &ok);
    if (!ok) return;                               // 取消则放弃

    int row = ui->table_bosses->rowCount();        // 新行索引
    ui->table_bosses->insertRow(row);              // 在表尾插入一行
    // 名称自动生成 "BOSS_1"、"BOSS_2"...（row 从 0 开始，故 +1）
    ui->table_bosses->setItem(row, 0, new QTableWidgetItem(QString("BOSS_%1").arg(row + 1)));
    ui->table_bosses->setItem(row, 1, new QTableWidgetItem(QString::number(hp)));  // 写入血量
}

// 删除当前选中的 BOSS 行。
void page_boss_battle::onDeleteBoss()
{
    int row = ui->table_bosses->currentRow();
    if (row >= 0)
        ui->table_bosses->removeRow(row);
}

// ========== 计算与结果展示 ==========

// 点击“计算”：收集技能与 BOSS 血量，运行分支限界求最优策略，保存并展示。
void page_boss_battle::onCalculate()
{
    QVector<Skill> skills = collectSkills();       // 读取所有技能
    if (skills.isEmpty()) {                        // 没有技能则无法计算
        QMessageBox::warning(this, "提示", "请先添加技能。");
        return;
    }
    if (ui->table_bosses->rowCount() == 0) {       // 没有 BOSS 也无法计算
        QMessageBox::warning(this, "提示", "请先添加BOSS。");
        return;
    }

    // 收集BOSS血量列表（按表格行顺序）
    QVector<int> bossHPs;
    for (int r = 0; r < ui->table_bosses->rowCount(); ++r) {
        auto hpItem = ui->table_bosses->item(r, 1);   // 第1列是血量
        if (hpItem)
            bossHPs.append(hpItem->text().toInt());
    }

    // 多BOSS分支限界计算：返回击败全部 BOSS 的最少回合数 + 技能释放序列
    BossResult result = calculateOptimalStrategy(bossHPs, skills);

    // 保存配置：把界面上的各项设置汇总到 BossConfig，供其它页面（如游玩页）读取
    BossConfig config;
    config.roundLimit = ui->spin_roundLimit->value();         // 回合上限设置
    config.coinConsumption = ui->spin_coinConsumption->value(); // 金币消耗设置
    config.skills = skills;                                    // 技能列表
    config.bArray = bossHPs;                                   // 全部 BOSS 的血量数组
    config.bossCount = bossHPs.size();                         // BOSS 数量
    if (bossHPs.size() > 0) {
        config.name = ui->table_bosses->item(0, 0)->text();    // 用第一个 BOSS 的名字做代表名
        config.hp = bossHPs[0];                                // 以及它的血量
    }
    MazeManager::instance()->setBossConfig(config);   // 存配置到全局管理器
    MazeManager::instance()->setBossResult(result);   // 存计算结果
    emit MazeManager::instance()->bossCalculated();   // 广播“BOSS 已计算完成”信号

    displayResult(result);                             // 在界面展示计算结果
}

// 把计算结果展示到界面：最少回合数、建议回合、复活费用，以及“重放”技能序列。
void page_boss_battle::displayResult(const BossResult &result)
{
    // minRounds >= 99999 是算法约定的“无解”哨兵值，表示按现有技能无法击败全部 BOSS。
    if (result.minRounds >= 99999) {
        ui->label_minRounds->setText("（1）最少回合数：无法击败");
        ui->text_skillSequence->clear();
        return;
    }

    // 显示最少回合数
    ui->label_minRounds->setText(
        QString("（1）最少回合数：%1").arg(result.minRounds));

    ui->spin_suggestedRounds->setValue(result.suggestedRounds);  // 建议回合数写入数值框

    // 复活金币 = 主干路金币*50 - 主干路陷阱*30
    int rvCost = 50; // 默认（拿不到迷宫时的兜底值）
    Maze *maze = MazeManager::instance()->getBestMaze();
    if (maze) {
        QVector<QPoint> path = maze->getPath();        // 迷宫的主干路径（起点到终点）
        QSet<QPoint> pathSet(path.begin(), path.end()); // 转成集合（此处未后续使用，仅构造）
        int pathCoins = 0, pathTraps = 0;              // 统计主干路上的金币/陷阱数
        auto grid = maze->grid();
        for (auto &p : path) {
            CellType t = grid[p.x()][p.y()];
            if (t == Coin) pathCoins++;
            else if (t == Trap) pathTraps++;
        }
        // 复活费用公式；qMax(1, ...) 保证费用至少为 1，避免出现 0 或负数
        rvCost = qMax(1, pathCoins * 50 - pathTraps * 30);
    }
    ui->spin_reviveCost->setValue(rvCost);                 // 复活费用
    ui->spin_roundLimit->setValue(result.suggestedRounds); // 回合上限设为建议回合数
    ui->spin_coinConsumption->setValue(rvCost);            // 金币消耗设为复活费用

    // 最优技能序列：把算法给出的技能索引序列逐回合“重放”，实时计算各 BOSS 剩余血量
    ui->text_skillSequence->clear();
    int bossIdx = 0;                                       // 当前正在攻击第几个 BOSS（从 0 计）
    // 当前 BOSS 的血量，初始为第一个 BOSS 的血量（若没有 BOSS 则为 0）
    int bossHP = ui->table_bosses->rowCount() > 0
        ? ui->table_bosses->item(0, 1)->text().toInt() : 0;
    for (int i = 0; i < result.skillSequence.size(); ++i) {
        int si = result.skillSequence[i];                  // 第 i 回合使用的技能索引
        if (si < 0 || si >= ui->table_skills->rowCount()) continue;  // 越界的索引跳过
        auto nameItem = ui->table_skills->item(si, 0);     // 该技能名称
        auto dmgItem = ui->table_skills->item(si, 1);      // 该技能伤害
        if (!nameItem || !dmgItem) continue;

        int dmg = dmgItem->text().toInt();
        bossHP -= dmg;                                     // 当前 BOSS 扣血
        // 组装本回合日志：qMax(0, bossHP) 保证显示的剩余血量不为负
        QString line = QString("第%1回合：%2 (伤害%3) → BOSS_%4 剩余HP:%5")
                           .arg(i + 1).arg(nameItem->text()).arg(dmg)
                           .arg(bossIdx + 1).arg(qMax(0, bossHP));
        if (bossHP <= 0) {                                 // 当前 BOSS 被击败
            bossIdx++;                                     // 切换到下一个 BOSS
            bossHP = 0;
            line += " ✓击败";
            // 若还有下一个 BOSS，读取它的血量作为新目标
            if (bossIdx < ui->table_bosses->rowCount())
                bossHP = ui->table_bosses->item(bossIdx, 1)->text().toInt();
        }
        ui->text_skillSequence->append(line);              // 追加到序列文本框
    }
}

// ========== 导出功能 ==========

// 导出：把当前迷宫（转成字符符号）、BOSS 血量、技能、回合与复活费用写成 JSON。
void page_boss_battle::onExportBoss()
{
    Maze *maze = MazeManager::instance()->getBestMaze();  // 需要有迷宫才能导出
    if (!maze) {
        QMessageBox::warning(this, "提示", "请先生成迷宫。");
        return;
    }

    // 文件名形如 maze_Prim_15x15.json（%2x%2 使用同一尺寸值两次）
    QString fileName = QString("maze_%1_%2x%2.json")
                           .arg(maze->algorithmName()).arg(maze->size());
    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {  // 打开失败则提示
        QMessageBox::warning(this, "导出失败",
                              QString("无法写入文件 %1").arg(fileName));
        return;
    }

    QJsonObject root;  // JSON 根对象

    // BOSS位置：E左边一格。endPos() 为终点坐标，列减 1 即其左邻格。
    QPoint ePos = maze->endPos();
    int bRow = ePos.x();
    int bCol = ePos.y() - 1;

    // 把迷宫二维格子转换成“字符符号”的二维数组
    QJsonArray mazeArray;
    auto grid = maze->grid();
    for (int r = 0; r < maze->size(); ++r) {
        QJsonArray rowArr;                          // 当前行的字符数组
        for (int c = 0; c < maze->size(); ++c) {
            CellType cell = grid[r][c];
            // 旧Boss格改为路径，E左边一格设为B（保证 B 只出现在终点左侧）
            if (cell == Boss) cell = Path;
            if (r == bRow && c == bCol) cell = Boss;
            // 按格子类型映射为约定的字符：#墙 空格路径 S起点 E终点 B boss G金币 T陷阱
            switch (cell) {
            case Wall:  rowArr.append(QString("#")); break;
            case Path:  rowArr.append(QString(" ")); break;
            case Start: rowArr.append(QString("S")); break;
            case End:   rowArr.append(QString("E")); break;
            case Boss:  rowArr.append(QString("B")); break;
            case Coin:  rowArr.append(QString("G")); break;
            case Trap:  rowArr.append(QString("T")); break;
            }
        }
        mazeArray.append(rowArr);                   // 把整行加入迷宫数组
    }
    root["maze"] = mazeArray;

    // B: [hp1, hp2, ...] 位置已标记在迷宫中（E左边B格子）
    QJsonArray bArray;
    for (int r = 0; r < ui->table_bosses->rowCount(); ++r)
        bArray.append(ui->table_bosses->item(r, 1)->text().toInt());  // 收集每个 BOSS 的血量
    root["B"] = bArray;

    // PlayerSkills: 每个技能写成 [伤害, 冷却] 的数对
    QJsonArray skillsArray;
    for (int r = 0; r < ui->table_skills->rowCount(); ++r) {
        QJsonArray skillPair;
        skillPair.append(ui->table_skills->item(r, 1)->text().toInt());  // 第1列伤害
        skillPair.append(ui->table_skills->item(r, 2)->text().toInt());  // 第2列冷却
        skillsArray.append(skillPair);
    }
    root["PlayerSkills"] = skillsArray;

    // 复活金币 = 主干路金币*50 - 主干路陷阱*30
    QVector<QPoint> path = maze->getPath();
    QSet<QPoint> pathSet2(path.begin(), path.end());  // 转集合（此处未后续使用）
    int pathCoins = 0, pathTraps = 0;
    for (auto &p : path) {
        CellType t = grid[p.x()][p.y()];
        if (t == Coin) pathCoins++;
        else if (t == Trap) pathTraps++;
    }
    int rvCost = qMax(1, pathCoins * 50 - pathTraps * 30);  // 至少为 1

    root["minRouds"] = ui->spin_roundLimit->value();   // 回合上限（注意此键名沿用既有拼写 minRouds）
    root["CoinConsumption"] = rvCost;                  // 复活消耗金币

    // 用 writeOrderedJson 按指定键顺序写出，保证 JSON 字段顺序稳定、可读
    QTextStream ts(&file);
    writeOrderedJson(ts, root, {"maze", "B", "PlayerSkills", "minRouds", "CoinConsumption"});
    file.close();

    QMessageBox::information(this, "导出成功",
                              QString("已导出到 %1").arg(fileName));
}

// 初始化技能表：设置 3 列、列头、4 个默认技能行及各列宽度。
void page_boss_battle::refreshSkillTable()
{
    ui->table_skills->setColumnCount(3);                                           // 三列
    ui->table_skills->setHorizontalHeaderLabels({"技能名称", "伤害", "冷却回合"}); // 列头
    ui->table_skills->setRowCount(4);                                              // 预置 4 行
    ui->table_skills->horizontalHeader()->setStretchLastSection(true);             // 末列拉伸
    ui->table_skills->setColumnWidth(0, 180);                                      // 名称列宽
    ui->table_skills->setColumnWidth(1, 80);                                       // 伤害列宽
    ui->table_skills->verticalHeader()->setDefaultSectionSize(30);                 // 行高
    // 以下逐格填入 4 个默认技能（名称/伤害/冷却）
    ui->table_skills->setItem(0, 0, new QTableWidgetItem("技能1"));
    ui->table_skills->setItem(0, 1, new QTableWidgetItem("8"));
    ui->table_skills->setItem(0, 2, new QTableWidgetItem("4"));
    ui->table_skills->setItem(1, 0, new QTableWidgetItem("技能2"));
    ui->table_skills->setItem(1, 1, new QTableWidgetItem("2"));
    ui->table_skills->setItem(1, 2, new QTableWidgetItem("0"));
    ui->table_skills->setItem(2, 0, new QTableWidgetItem("技能3"));
    ui->table_skills->setItem(2, 1, new QTableWidgetItem("4"));
    ui->table_skills->setItem(2, 2, new QTableWidgetItem("2"));
    ui->table_skills->setItem(3, 0, new QTableWidgetItem("技能4"));
    ui->table_skills->setItem(3, 1, new QTableWidgetItem("6"));
    ui->table_skills->setItem(3, 2, new QTableWidgetItem("3"));
}
