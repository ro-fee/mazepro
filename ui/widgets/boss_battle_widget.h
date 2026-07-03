// ============================================================================
// 文件：boss_battle_widget.h —— BOSS 战交互控件的类声明
// ----------------------------------------------------------------------------
// 本控件负责整个“打 BOSS”小游戏的界面和回合制逻辑：
//   界面部分：BOSS 血条、玩家血条、金币显示、若干技能按钮、战斗日志文本框，
//             全部在 setupUI() 中用代码动态创建（没有用 .ui 设计文件）。
//   逻辑部分：玩家点技能按钮 -> playerAction 结算伤害并处理冷却 ->
//             BOSS 自动反击 -> 判定胜负 -> 回合数 +1，循环往复。
// 战斗结果通过三个信号（battleWon / battleLost / gameOver）通知外部，
// 由外部页面决定后续（弹窗、扣金币复活、结束游戏等）。
// ============================================================================
#ifndef BOSS_BATTLE_WIDGET_H   // 头文件保护宏，避免重复包含
#define BOSS_BATTLE_WIDGET_H

#include <QWidget>       // 控件基类
#include <QLabel>        // 文本/表情标签（BOSS 名、金币、回合信息）
#include <QProgressBar>  // 进度条，这里当作血条使用
#include <QPushButton>   // 技能按钮
#include <QTextEdit>     // 多行文本框，用作战斗日志
#include "core/boss_battle.h"  // BossConfig / Skill 等战斗配置数据结构定义

// BOSS战交互控件
// 提供完整的BOSS战界面：BOSS血条、玩家状态、技能按钮、战斗日志
// 支持玩家手动选择技能，BOSS自动反击，以及复活机制
class BossBattleWidget : public QWidget
{
    Q_OBJECT   // 启用信号槽机制的必需宏

public:
    // 构造函数，explicit 防止隐式转换；parent 用于 Qt 父子内存管理
    explicit BossBattleWidget(QWidget *parent = nullptr);

    void setBossConfig(const BossConfig &config);   // 设置BOSS配置
    void setPlayerCoins(int coins);                  // 设置玩家金币
    void startBattle();                              // 开始战斗
    void reviveBattle();                             // 复活并继续战斗
    void resetBattle();                              // 完全重置战斗

signals:
    // 信号只声明不实现，由 moc 自动生成；emit 时通知所有连接的槽
    void battleWon(int remainingCoins, int rounds);                    // 胜利信号
    void battleLost(int remainingCoins, int reviveCost);               // 失败（可复活）
    void gameOver(const QString &reason);                               // 游戏结束

public slots:
    // 槽函数：可被信号连接触发，这里由技能按钮的 clicked 信号调用
    void playerAction(int skillIndex);  // 玩家选择技能执行

private:
    void bossAttack();         // BOSS回合反击
    void updateUI();           // 更新界面显示
    void checkBattleEnd();     // 检查战斗结束条件
    void setupUI();            // 初始化界面布局

    // BOSS配置与状态
    BossConfig m_bossConfig;         // BOSS配置数据
    bool m_battleOver;               // 战斗是否结束
    int m_bossHP;                    // BOSS当前血量
    int m_playerHP;                  // 玩家当前血量
    int m_playerCoins;               // 玩家当前金币
    int m_currentRound;              // 当前回合数
    int m_roundLimit;                // 回合上限
    int m_coinConsumption;          // 复活金币消耗
    QVector<int> m_skillCooldowns;  // 每个技能的剩余冷却回合

    // 界面控件
    QLabel *m_labelBossName;              // BOSS名称标签
    QProgressBar *m_barBossHP;            // BOSS血条
    QProgressBar *m_barPlayerHP;          // 玩家血条
    QLabel *m_labelPlayerHP;              // 玩家HP标签
    QLabel *m_labelPlayerCoins;           // 玩家金币标签
    QLabel *m_labelRoundInfo;             // 回合信息标签
    QTextEdit *m_textBattleLog;           // 战斗日志文本框
    QVector<QPushButton*> m_skillButtons; // 技能按钮列表
};

#endif // BOSS_BATTLE_WIDGET_H
