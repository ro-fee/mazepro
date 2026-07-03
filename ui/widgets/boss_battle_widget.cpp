// ============================================================================
// 文件：boss_battle_widget.cpp —— BOSS 战交互控件的实现
// ----------------------------------------------------------------------------
// 阅读顺序：构造 -> setupUI(纯代码搭界面) -> setBossConfig(按配置重建技能按钮)
// -> startBattle/reviveBattle/resetBattle(战斗生命周期) -> playerAction(玩家出招)
// -> bossAttack(BOSS 反击) -> checkBattleEnd(胜负判定) -> updateUI(刷新显示)。
// 回合流程核心在 playerAction 中体现。
// ============================================================================
#include "boss_battle_widget.h"
#include <QVBoxLayout>       // 垂直布局
#include <QHBoxLayout>       // 水平布局
#include <QGroupBox>         // 带标题边框的分组容器
#include <QScrollArea>       // 滚动区域（此文件当前包含但主要为潜在扩展预留）
#include <QRandomGenerator>  // 随机数生成器，用于 BOSS 攻击的随机浮动

// ========== 构造与界面搭建 ==========

// 构造函数：用初始化列表给战斗状态设默认值，然后搭建界面。
// 这些默认值在 setBossConfig / startBattle 被调用后通常会被覆盖。
BossBattleWidget::BossBattleWidget(QWidget *parent)
    : QWidget(parent)
    , m_battleOver(false)   // 战斗尚未结束
    , m_bossHP(100)         // BOSS 默认血量
    , m_playerHP(50)        // 玩家默认血量
    , m_playerCoins(150)    // 玩家默认金币
    , m_currentRound(1)     // 从第 1 回合开始
    , m_roundLimit(20)      // 默认回合上限
    , m_coinConsumption(5)  // 默认复活所需金币
{
    setupUI();   // 构造时立即把界面搭好
}

// 纯代码搭建整个战斗界面。用嵌套的布局(Layout)自动排列控件，
// 用样式表(setStyleSheet, 类似 CSS)美化外观。
void BossBattleWidget::setupUI()
{
    // 主布局：垂直方向，把各区块从上到下依次堆叠；传 this 表示直接作用于本控件
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    // ---- 顶部信息栏：BOSS名称 + 回合信息 ----
    QHBoxLayout *topLayout = new QHBoxLayout();   // 水平布局，左右并排
    m_labelBossName = new QLabel("终点守卫者", this);  // BOSS 名称标签
    m_labelBossName->setAlignment(Qt::AlignCenter);    // 文字居中
    // 样式：大号加粗红字（下方 setStyleSheet 的字符串内容不可改动）
    m_labelBossName->setStyleSheet("font-size: 20px; font-weight: bold; color: #FF4444;");
    m_labelRoundInfo = new QLabel("当前回合：1 / 限定回合：20", this);  // 回合信息标签
    m_labelRoundInfo->setAlignment(Qt::AlignCenter);
    // 样式：16 号字
    m_labelRoundInfo->setStyleSheet("font-size: 16px;");
    topLayout->addWidget(m_labelBossName);   // 名称放左
    topLayout->addWidget(m_labelRoundInfo);  // 回合信息放右
    mainLayout->addLayout(topLayout);        // 把顶部行加入主布局

    // ---- BOSS状态区域 ----
    QGroupBox *bossGroup = new QGroupBox("BOSS状态", this);  // 带“BOSS状态”标题的分组框
    // 样式：红色边框 + 深红渐变背景，营造危险氛围
    bossGroup->setStyleSheet(
        "QGroupBox { font-weight: bold; font-size: 16px; color: #FF4444; "
        "border: 2px solid #CC0000; border-radius: 10px; margin-top: 12px; padding-top: 20px; "
        "background: qlineargradient(x1:0,y1:0,x2:0,y2:1, stop:0 #2A0A0A, stop:1 #1A0000); }"
        "QGroupBox::title { color: #FF4444; }");
    QVBoxLayout *bossLayout = new QVBoxLayout(bossGroup);   // BOSS 区内部垂直布局
    // BOSS图标（用一个 emoji 龙作为图标）
    QLabel *bossIcon = new QLabel("🐉", this);
    bossIcon->setAlignment(Qt::AlignCenter);
    // 样式：超大字号显示 emoji，无边框透明背景
    bossIcon->setStyleSheet("font-size: 64px; border: none; background: transparent;");
    bossLayout->addWidget(bossIcon);
    // BOSS血条：红色渐变
    m_barBossHP = new QProgressBar(this);
    m_barBossHP->setRange(0, 100);          // 取值范围 0~100（后续按配置改）
    m_barBossHP->setValue(100);             // 初始满血
    m_barBossHP->setTextVisible(true);      // 在条上显示文字
    m_barBossHP->setFormat("BOSS HP: %v/%m");  // %v=当前值，%m=最大值
    // 样式：红色渐变填充块 + 红边框
    m_barBossHP->setStyleSheet(
        "QProgressBar { border: 2px solid #CC0000; border-radius: 8px; height: 30px; "
        "background: #333; text-align: center; color: white; font-size: 14px; }"
        "QProgressBar::chunk { background: qlineargradient(x1:0,y1:0,x2:0,y2:1,"
        "stop:0 #FF4444, stop:1 #CC0000); border-radius: 6px; }");
    bossLayout->addWidget(m_barBossHP);      // 血条加入 BOSS 区
    mainLayout->addWidget(bossGroup);        // BOSS 区加入主布局

    // ---- 分隔线 ----
    QFrame *line = new QFrame(this);
    line->setFrameShape(QFrame::HLine);   // 设为水平线，分隔 BOSS 区与玩家区
    mainLayout->addWidget(line);

    // ---- 玩家状态区域 ----
    QHBoxLayout *playerLayout = new QHBoxLayout();   // 玩家信息水平排列
    QLabel *playerIcon = new QLabel("🧑", this);      // 玩家 emoji 图标
    // 样式：中等字号显示玩家 emoji
    playerIcon->setStyleSheet("font-size: 40px;");
    playerLayout->addWidget(playerIcon);

    // 玩家血条：蓝色渐变
    m_barPlayerHP = new QProgressBar(this);
    m_barPlayerHP->setRange(0, 50);          // 玩家血量范围 0~50
    m_barPlayerHP->setValue(50);             // 初始满血
    m_barPlayerHP->setTextVisible(true);
    m_barPlayerHP->setFormat("HP: %v/%m");   // 显示 当前/最大
    // 样式：蓝色渐变填充 + 蓝边框
    m_barPlayerHP->setStyleSheet(
        "QProgressBar { border: 2px solid #4169E1; border-radius: 8px; height: 25px; "
        "background: #333; text-align: center; color: white; }"
        "QProgressBar::chunk { background: qlineargradient(x1:0,y1:0,x2:0,y2:1,"
        "stop:0 #4169E1, stop:1 #2A4AB0); border-radius: 6px; }");
    playerLayout->addWidget(m_barPlayerHP);

    // 金币显示
    m_labelPlayerCoins = new QLabel("金币：150", this);
    // 样式：金色加粗字
    m_labelPlayerCoins->setStyleSheet("font-size: 14px; font-weight: bold; color: #FFD700;");
    playerLayout->addWidget(m_labelPlayerCoins);
    mainLayout->addLayout(playerLayout);

    // ---- 技能按钮区域 ----
    QGroupBox *skillGroup = new QGroupBox("技能", this);
    // 给分组框起对象名，稍后 setBossConfig 里用 findChild 按此名字找回它来加按钮
    skillGroup->setObjectName("skillGroup");
    QVBoxLayout *skillLayout = new QVBoxLayout(skillGroup);   // 技能按钮竖排

    // 默认技能1（这些是未配置 BOSS 时的占位按钮，setBossConfig 会替换掉）
    QPushButton *btnSkill0 = new QPushButton("技能1 | 伤害8 | 冷却4回合", this);
    btnSkill0->setMinimumSize(180, 50);   // 保证按钮足够大好点击
    // 样式：绿色渐变，含 hover 悬停高亮和 disabled 禁用（冷却中）灰化
    btnSkill0->setStyleSheet(
        "QPushButton { background: qlineargradient(x1:0,y1:0,x2:0,y2:1,"
        "stop:0 #50C878, stop:1 #40B868); color: white; font-size: 14px; font-weight: bold; "
        "border-radius: 8px; border: 2px solid #30A858; }"
        "QPushButton:hover { background: qlineargradient(x1:0,y1:0,x2:0,y2:1,"
        "stop:0 #60D888, stop:1 #50C878); }"
        "QPushButton:disabled { background: #AAAAAA; color: #DDDDDD; border: 2px solid #999999; }");
    skillLayout->addWidget(btnSkill0);

    QPushButton *btnSkill1 = new QPushButton("技能2 | 伤害2 | 无冷却", this);
    btnSkill1->setMinimumSize(180, 50);
    // 样式：蓝色渐变按钮
    btnSkill1->setStyleSheet(
        "QPushButton { background: qlineargradient(x1:0,y1:0,x2:0,y2:1,"
        "stop:0 #5B8DEF, stop:1 #4A7ADF); color: white; font-size: 14px; font-weight: bold; "
        "border-radius: 8px; border: 2px solid #3A6ACF; }"
        "QPushButton:hover { background: qlineargradient(x1:0,y1:0,x2:0,y2:1,"
        "stop:0 #6B9DFF, stop:1 #5A8AEF); }"
        "QPushButton:disabled { background: #AAAAAA; color: #DDDDDD; border: 2px solid #999999; }");
    skillLayout->addWidget(btnSkill1);

    QPushButton *btnSkill2 = new QPushButton("技能3 | 伤害4 | 冷却2回合", this);
    btnSkill2->setMinimumSize(180, 50);
    // 样式：橙色渐变按钮
    btnSkill2->setStyleSheet(
        "QPushButton { background: qlineargradient(x1:0,y1:0,x2:0,y2:1,"
        "stop:0 #FF8C00, stop:1 #E67E00); color: white; font-size: 14px; font-weight: bold; "
        "border-radius: 8px; border: 2px solid #CC6E00; }"
        "QPushButton:hover { background: qlineargradient(x1:0,y1:0,x2:0,y2:1,"
        "stop:0 #FF9C20, stop:1 #F68E10); }"
        "QPushButton:disabled { background: #AAAAAA; color: #DDDDDD; border: 2px solid #999999; }");
    skillLayout->addWidget(btnSkill2);

    QPushButton *btnSkill3 = new QPushButton("技能4 | 伤害6 | 冷却3回合", this);
    btnSkill3->setMinimumSize(180, 50);
    // 样式：紫色渐变按钮
    btnSkill3->setStyleSheet(
        "QPushButton { background: qlineargradient(x1:0,y1:0,x2:0,y2:1,"
        "stop:0 #9C27B0, stop:1 #7B1FA2); color: white; font-size: 14px; font-weight: bold; "
        "border-radius: 8px; border: 2px solid #6A1B9A; }"
        "QPushButton:hover { background: qlineargradient(x1:0,y1:0,x2:0,y2:1,"
        "stop:0 #AB47BC, stop:1 #8E24AA); }"
        "QPushButton:disabled { background: #AAAAAA; color: #DDDDDD; border: 2px solid #999999; }");
    skillLayout->addWidget(btnSkill3);

    // 把 4 个按钮登记进技能按钮列表，便于后续按下标启用/禁用/改文字
    m_skillButtons.append(btnSkill0);
    m_skillButtons.append(btnSkill1);
    m_skillButtons.append(btnSkill2);
    m_skillButtons.append(btnSkill3);
    mainLayout->addWidget(skillGroup);   // 技能区加入主布局

    // 把每个按钮的点击信号连到对应下标的 playerAction。
    // lambda 捕获 this 以调用成员函数，并把技能编号固定传入
    connect(btnSkill0, &QPushButton::clicked, this, [this]() { playerAction(0); });
    connect(btnSkill1, &QPushButton::clicked, this, [this]() { playerAction(1); });
    connect(btnSkill2, &QPushButton::clicked, this, [this]() { playerAction(2); });
    connect(btnSkill3, &QPushButton::clicked, this, [this]() { playerAction(3); });

    // ---- 战斗日志区域 ----
    QGroupBox *logGroup = new QGroupBox("战斗日志", this);
    QVBoxLayout *logLayout = new QVBoxLayout(logGroup);
    m_textBattleLog = new QTextEdit(this);
    m_textBattleLog->setReadOnly(true);       // 只读，玩家不能编辑日志
    m_textBattleLog->setMinimumHeight(120);   // 保证能显示若干行
    // 样式：深色背景浅灰字，小号，像终端日志
    m_textBattleLog->setStyleSheet("background: #1E1E1E; color: #CCCCCC; font-size: 12px;");
    logLayout->addWidget(m_textBattleLog);
    mainLayout->addWidget(logGroup);
}

// ========== BOSS配置 ==========

// 根据传入的 BOSS 配置重建战斗数据和技能按钮。
// 这是把 setupUI 里那批占位按钮换成“本场 BOSS 真正技能”的地方。
void BossBattleWidget::setBossConfig(const BossConfig &config)
{
    m_bossConfig = config;                        // 保存整份配置备用
    m_bossHP = config.hp;                         // BOSS 血量取配置
    m_roundLimit = config.roundLimit;             // 回合上限取配置
    m_coinConsumption = config.coinConsumption;   // 复活金币消耗取配置
    m_labelBossName->setText(config.name);        // 更新界面上的 BOSS 名
    m_barBossHP->setRange(0, config.hp);          // 血条最大值改成 BOSS 满血
    m_barBossHP->setValue(config.hp);             // 血条置满
    // 冷却数组：长度=技能数，全部初始化为 0（都可用）
    m_skillCooldowns = QVector<int>(config.skills.size(), 0);

    // 清除旧技能按钮，创建新按钮
    for (auto btn : m_skillButtons)
        delete btn;               // 逐个删除旧按钮控件，释放内存
    m_skillButtons.clear();       // 清空列表

    // 遍历配置里的每个技能，为其造一个按钮
    for (int i = 0; i < config.skills.size(); ++i) {
        QPushButton *btn = new QPushButton(
            // 按钮文字格式：“技能名 | 伤害X | 冷却Y回合”，
            // arg 依次替换 %1 %2 %3
            QString("%1 | 伤害%2 | 冷却%3回合")
                .arg(config.skills[i].name)
                .arg(config.skills[i].damage)
                .arg(config.skills[i].cooldown), this);
        btn->setMinimumSize(180, 50);
        // 样式：统一蓝色渐变（含 hover 与 disabled 态）
        btn->setStyleSheet(
            "QPushButton { background: qlineargradient(x1:0,y1:0,x2:0,y2:1,"
            "stop:0 #5B8DEF, stop:1 #4A7ADF); color: white; font-size: 14px; "
            "font-weight: bold; border-radius: 8px; border: 2px solid #3A6ACF; }"
            "QPushButton:hover { background: qlineargradient(x1:0,y1:0,x2:0,y2:1,"
            "stop:0 #6B9DFF, stop:1 #5A8AEF); }"
            "QPushButton:disabled { background: #AAAAAA; color: #DDDDDD; "
            "border: 2px solid #999999; }");
        m_skillButtons.append(btn);   // 登记进列表
        // 点击连到 playerAction(i)；lambda 按值捕获 i，锁定这个按钮的技能编号
        connect(btn, &QPushButton::clicked, this, [this, i]() { playerAction(i); });

        // 找到技能组框并添加按钮（用之前设的对象名 "skillGroup" 检索）
        QGroupBox *skillGroup = findChild<QGroupBox*>("skillGroup");
        if (skillGroup) {
            // 把新按钮插入技能组框已有的布局中
            skillGroup->layout()->addWidget(btn);
        }
    }

    updateUI();   // 刷新界面，让血条、金币、按钮文字与新配置同步
}

// 外部设置玩家金币（例如迷宫里捡到金币后同步过来），随即刷新显示
void BossBattleWidget::setPlayerCoins(int coins)
{
    m_playerCoins = coins;
    updateUI();
}

// ========== 战斗流程控制 ==========

// 开始战斗：重置玩家侧状态与回合，清空日志并打印开场白。
// 注意此函数不重置 BOSS 血量（BOSS 血由 setBossConfig/resetBattle 负责）。
void BossBattleWidget::startBattle()
{
    // 初始化战斗状态
    m_battleOver = false;   // 标记战斗进行中
    m_currentRound = 1;     // 回合归 1
    m_playerHP = 50;        // 玩家回满血
    // 所有技能冷却清零
    m_skillCooldowns = QVector<int>(m_bossConfig.skills.size(), 0);
    m_textBattleLog->clear();   // 清空上一场日志
    // 打印开场信息：BOSS 名、数量、血量。字符串用 + 拼接，
    // 数字用 QString::number / arg 转成文本
    m_textBattleLog->append("⚔ 战斗开始！面对 " + m_bossConfig.name +
                            QString(" ×%1").arg(m_bossConfig.bossCount) +
                            " (HP: " + QString::number(m_bossHP) + ")");
    updateUI();
}

// 复活并继续：仅恢复玩家血量与冷却，保留 BOSS 当前残血（不会重打满血 BOSS）
void BossBattleWidget::reviveBattle()
{
    // 复活：恢复满血，清除冷却
    m_battleOver = false;   // 重新进入可战斗状态
    m_playerHP = 50;        // 玩家满血复活
    // 冷却全清，复活后所有技能立即可用
    m_skillCooldowns = QVector<int>(m_bossConfig.skills.size(), 0);
    m_textBattleLog->append("💊 已复活！继续战斗！");
    updateUI();
}

// 完全重置：连 BOSS 血量也恢复满，再走一遍 startBattle
void BossBattleWidget::resetBattle()
{
    m_bossHP = m_bossConfig.hp;   // BOSS 回满血
    startBattle();                // 复用开始战斗逻辑重置玩家侧
}

// ========== 玩家行动 ==========

// 玩家出招：一个完整回合的核心流程。
// 顺序：校验 -> 结算玩家伤害 -> 推进其他技能冷却 -> 设置本技能冷却 -> 记日志
//       -> 判胜负(BOSS 死则停) -> BOSS 反击 -> 再判胜负 -> 回合数+1 -> 刷新。
void BossBattleWidget::playerAction(int skillIndex)
{
    // 战斗已结束或技能不可用，忽略（三重防御）
    if (m_battleOver) return;                                        // 战斗已结束
    if (skillIndex < 0 || skillIndex >= m_bossConfig.skills.size()) return;  // 下标越界
    if (m_skillCooldowns[skillIndex] > 0) return;                   // 该技能冷却中

    // 使用技能：先tick旧冷却（跳过本次技能），再设新冷却
    const Skill &skill = m_bossConfig.skills[skillIndex];  // 取用引用避免复制
    m_bossHP -= skill.damage;                              // BOSS 扣血
    // 遍历所有技能，把“正在冷却且不是本次使用的”这些技能冷却各减 1；
    // 之所以先减、且跳过本技能，是为了不误减本次刚要设置冷却的这个技能
    for (int i = 0; i < m_skillCooldowns.size(); ++i)
        if (m_skillCooldowns[i] > 0 && i != skillIndex)
            m_skillCooldowns[i]--;
    m_skillCooldowns[skillIndex] = skill.cooldown;   // 本技能进入完整冷却

    // 记录本回合出招日志
    m_textBattleLog->append(QString("⚔ 回合%1：使用【%2】，造成 %3 点伤害")
                                .arg(m_currentRound).arg(skill.name).arg(skill.damage));

    checkBattleEnd();          // 先判定：这一击是否已击败 BOSS
    if (m_bossHP <= 0) return; // BOSS 已死则本回合结束，不再挨打也不推进回合

    bossAttack();              // BOSS 反击，扣玩家血
    checkBattleEnd();          // 再判定：玩家是否倒下 / 回合是否耗尽

    ++m_currentRound;          // 回合数推进
    updateUI();                // 刷新血条、金币、按钮冷却显示
}

// ========== BOSS反击 ==========

// BOSS 反击：基础攻击力加一点随机浮动，对玩家造成伤害并记日志。
void BossBattleWidget::bossAttack()
{
    // BOSS攻击力 = 基础攻击 + 随机0-5点
    // 配置里基础攻击 >0 就用配置，否则兜底为 5
    int base = m_bossConfig.bossAttackDmg > 0 ? m_bossConfig.bossAttackDmg : 5;
    // bounded(6) 返回 0~5 的随机整数，形成 [base, base+5] 的伤害区间
    int bossDamage = base + QRandomGenerator::global()->bounded(6);
    m_playerHP -= bossDamage;   // 玩家扣血
    // 记录反击日志，含本次伤害和玩家剩余血量
    m_textBattleLog->append(QString("💥 BOSS攻击！对你造成 %1 点伤害 (剩余HP: %2)")
                                .arg(bossDamage).arg(m_playerHP));
}

// ========== 胜负判定 ==========

// 胜负判定：按优先级检查三种结束条件，并发出相应信号通知外部。
// 优先级：BOSS 死(胜) > 玩家死(可复活则 battleLost，否则 gameOver) > 回合耗尽(gameOver)。
void BossBattleWidget::checkBattleEnd()
{
    if (m_battleOver) return;   // 已结束就不再重复判定/重复发信号

    if (m_bossHP <= 0) {
        // 胜利条件：BOSS血量降至0或以下
        m_battleOver = true;    // 锁定结束状态
        m_textBattleLog->append("🏆 胜利！击败了 " + m_bossConfig.name + "！");
        // 发出胜利信号，携带剩余金币和用掉的回合数
        emit battleWon(m_playerCoins, m_currentRound);
    } else if (m_playerHP <= 0) {
        // 玩家死亡：检查是否有足够金币复活
        m_textBattleLog->append("💀 你被击败了...");
        if (m_playerCoins >= m_coinConsumption) {
            // 金币够复活：不锁定结束（等外部扣钱后调 reviveBattle），
            // 发出可复活的失败信号
            emit battleLost(m_playerCoins, m_coinConsumption);
        } else {
            // 金币不足：真正结束游戏
            m_battleOver = true;
            emit gameOver("金币不足，无法复活。");
        }
    } else if (m_currentRound >= m_roundLimit) {
        // 回合数耗尽：战斗失败
        m_battleOver = true;
        m_textBattleLog->append("⏰ 回合数达到上限！战斗失败！");
        emit gameOver("回合耗尽，战斗失败！");
    }
}

// ========== 界面更新 ==========

// 界面刷新：把内存中的战斗状态同步到血条、标签和技能按钮上。
void BossBattleWidget::updateUI()
{
    // 更新进度条和标签。qMax(0, ...) 防止血量为负导致进度条显示异常
    m_barBossHP->setValue(qMax(0, m_bossHP));
    m_barPlayerHP->setValue(qMax(0, m_playerHP));
    m_labelPlayerCoins->setText(QString("金币：%1").arg(m_playerCoins));
    m_labelRoundInfo->setText(QString("当前回合：%1 / 限定回合：%2")
                                  .arg(m_currentRound).arg(m_roundLimit));

    // 更新技能按钮状态：冷却中的技能显示剩余冷却回合数
    // 循环条件同时限制按钮数和冷却数组长度，防止两者不一致时越界
    for (int i = 0; i < m_skillButtons.size() && i < m_skillCooldowns.size(); ++i) {
        // 冷却为 0 才可点，否则禁用（禁用态会套用样式表里的灰色 disabled 外观）
        m_skillButtons[i]->setEnabled(m_skillCooldowns[i] == 0);
        if (m_skillCooldowns[i] > 0) {
            // 冷却中：按钮文字显示“技能名 | 冷却中(剩余回合)”
            m_skillButtons[i]->setText(
                QString("%1 | 冷却中(%2)")
                    .arg(m_bossConfig.skills[i].name)
                    .arg(m_skillCooldowns[i]));
        } else {
            // 可用：恢复显示完整的“技能名 | 伤害 | 冷却”信息
            m_skillButtons[i]->setText(
                QString("%1 | 伤害%2 | 冷却%3回合")
                    .arg(m_bossConfig.skills[i].name)
                    .arg(m_bossConfig.skills[i].damage)
                    .arg(m_bossConfig.skills[i].cooldown));
        }
    }
}
