// ============================================================================
// page_boss_battle.h —— “BOSS 战策略计算”页面的类声明头文件
// ----------------------------------------------------------------------------
// 本页面的功能概述：
//   1. 维护两张表格：技能表(名称/伤害/冷却回合) 与 BOSS 表(名称/血量)。
//   2. 用户点击“计算”后，收集所有 BOSS 的血量与所有技能，调用
//      calculateOptimalStrategy() ——一个“多 BOSS 的分支限界(Branch & Bound)”
//      算法，求出击败所有 BOSS 所需的“最少回合数”以及对应的技能释放顺序。
//   3. displayResult 会把这条技能序列“重放”一遍，逐回合计算每个 BOSS 的剩余血量。
//   4. 支持把当前迷宫与 BOSS/技能配置导出为 maze_<算法>_<n>x<n>.json 文件。
// ============================================================================
#ifndef PAGE_BOSS_BATTLE_H          // 头文件保护宏：防止本头文件被重复包含
#define PAGE_BOSS_BATTLE_H

#include <QWidget>                  // Qt 基础控件类，本页面继承自它
#include "core/boss_battle.h"       // BOSS 战算法接口：Skill / BossResult / calculateOptimalStrategy

// 前置声明由 .ui 文件生成的界面类。
namespace Ui {
class page_boss_battle;
}

// page_boss_battle：BOSS 战策略计算页面控件。
class page_boss_battle : public QWidget
{
    Q_OBJECT                        // 启用 Qt 信号槽机制

public:
    explicit page_boss_battle(QWidget *parent = nullptr);  // 构造函数
    ~page_boss_battle();                                   // 析构函数

signals:
    void navigateTo(int pageIndex); // 导航信号：请求切换到指定页面

private slots:                      // 响应界面操作的槽函数
    void onAddSkill();              // 添加一个技能（弹窗输入名称/伤害/冷却）
    void onDeleteSkill();           // 删除当前选中的技能行
    void onAddBoss();               // 添加一个 BOSS（弹窗输入血量）
    void onDeleteBoss();            // 删除当前选中的 BOSS 行
    void onCalculate();             // 收集数据并计算最优策略，展示结果
    void onExportBoss();            // 导出迷宫与 BOSS 配置为 JSON 文件

private:
    void setupConnections();        // 建立按钮的信号槽连接
    void refreshSkillTable();       // 初始化技能表（列头、默认 4 个技能）
    QVector<Skill> collectSkills(); // 从技能表格读取所有技能，返回 Skill 列表
    void displayResult(const BossResult &result);  // 把计算结果渲染到界面

    Ui::page_boss_battle *ui;       // 指向 .ui 生成的界面对象
};

#endif // PAGE_BOSS_BATTLE_H
