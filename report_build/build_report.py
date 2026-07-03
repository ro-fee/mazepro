# -*- coding: utf-8 -*-
"""Build the MazeGame course-design report by reusing the reference docx as a
style template (Heading 1/2/3 = SimHei bold, Normal = body). Faithful to real
source code under core/ and ui/."""
import copy
from docx import Document
from docx.shared import Pt, RGBColor
from docx.enum.text import WD_ALIGN_PARAGRAPH as ALIGN
from docx.enum.text import WD_BREAK
from docx.oxml.ns import qn
from docx.oxml import OxmlElement

TEMPLATE = "人工智能2403-20245616-刘禹豪.docx"
OUTPUT = "人工智能2403-20245616-MazeGame课程设计报告.docx"

doc = Document(TEMPLATE)

# ---- clear body, keep trailing sectPr (preserves header/footer refs) ----
body = doc.element.body
for child in list(body):
    if child.tag != qn('w:sectPr'):
        body.remove(child)

# ---- fix running header (template still carries the old SGC title) ----
HEADER_TEXT = "MazeGame——算法驱动的迷宫探险游戏的设计与实现"
for _sec in doc.sections:
    _hdr = _sec.header
    _hdr.is_linked_to_previous = False
    _done = False
    for _p in _hdr.paragraphs:
        if _p.runs:
            _p.runs[0].text = HEADER_TEXT if not _done else ""
            for _r in _p.runs[1:]:
                _r.text = ""
            _done = True
        elif not _done:
            _r = _p.add_run(HEADER_TEXT)
            _done = True

# ---- each H1 (chapter/major section) starts on a new page ----
doc.styles['Heading 1'].paragraph_format.page_break_before = True

# ---------- low-level helpers ----------
def _set_east_asian(run, font="宋体"):
    run.font.name = font
    rpr = run._element.get_or_add_rPr()
    rfonts = rpr.find(qn('w:rFonts'))
    if rfonts is None:
        rfonts = OxmlElement('w:rFonts')
        rpr.append(rfonts)
    rfonts.set(qn('w:eastAsia'), font)
    rfonts.set(qn('w:ascii'), font)
    rfonts.set(qn('w:hAnsi'), font)

def para(text="", style=None, align=None, size=None, bold=None,
         font=None, space_before=None, space_after=None, indent_cm=None):
    p = doc.add_paragraph(style=style)
    if align is not None:
        p.alignment = align
    if text:
        r = p.add_run(text)
        if size is not None:
            r.font.size = Pt(size)
        if bold is not None:
            r.font.bold = bold
        if font is not None:
            _set_east_asian(r, font)
    pf = p.paragraph_format
    if space_before is not None:
        pf.space_before = Pt(space_before)
    if space_after is not None:
        pf.space_after = Pt(space_after)
    if indent_cm is not None:
        from docx.shared import Cm
        pf.first_line_indent = Cm(indent_cm)
    return p

def h1(text): return doc.add_paragraph(text, style="Heading 1")
def h2(text): return doc.add_paragraph(text, style="Heading 2")
def h3(text): return doc.add_paragraph(text, style="Heading 3")

def body_p(text):
    """Justified body paragraph with first-line indent, 宋体 12pt."""
    p = doc.add_paragraph(style="Normal")
    p.alignment = ALIGN.JUSTIFY
    r = p.add_run(text)
    r.font.size = Pt(12)
    _set_east_asian(r, "宋体")
    p.paragraph_format.first_line_indent = Pt(24)
    p.paragraph_format.line_spacing = 1.5
    return p

def page_break():
    # Chapter/major-section breaks are driven by Heading 1's pageBreakBefore,
    # so an explicit break here would create a blank page. Kept as a no-op so
    # the call sites still read as section boundaries.
    return

def _shade(p, fill="F2F2F2"):
    pPr = p._p.get_or_add_pPr()
    shd = OxmlElement('w:shd')
    shd.set(qn('w:val'), 'clear')
    shd.set(qn('w:color'), 'auto')
    shd.set(qn('w:fill'), fill)
    pPr.append(shd)

def _border(p):
    pPr = p._p.get_or_add_pPr()
    pbdr = OxmlElement('w:pBdr')
    for edge in ('top', 'left', 'bottom', 'right'):
        e = OxmlElement('w:' + edge)
        e.set(qn('w:val'), 'single')
        e.set(qn('w:sz'), '6')
        e.set(qn('w:space'), '4')
        e.set(qn('w:color'), 'BFBFBF')
        pbdr.append(e)
    pPr.append(pbdr)

def code_block(lines):
    """One shaded, bordered paragraph holding monospace code lines."""
    p = doc.add_paragraph(style="Normal")
    p.alignment = ALIGN.LEFT
    pf = p.paragraph_format
    pf.left_indent = Pt(12)
    pf.space_before = Pt(4)
    pf.space_after = Pt(8)
    pf.line_spacing = 1.0
    for i, ln in enumerate(lines):
        r = p.add_run(ln)
        r.font.name = "Consolas"
        r.font.size = Pt(10)
        rpr = r._element.get_or_add_rPr()
        rfonts = rpr.find(qn('w:rFonts'))
        if rfonts is None:
            rfonts = OxmlElement('w:rFonts'); rpr.append(rfonts)
        rfonts.set(qn('w:ascii'), "Consolas")
        rfonts.set(qn('w:hAnsi'), "Consolas")
        rfonts.set(qn('w:eastAsia'), "宋体")
        if i != len(lines) - 1:
            r.add_break()
    _shade(p, "F4F4F4")
    _border(p)
    return p

_fig_no = [0]
def figure(desc, caption):
    """Placeholder box paragraph + figure caption below."""
    _fig_no[0] += 1
    n = _fig_no[0]
    box = doc.add_paragraph(style="Normal")
    box.alignment = ALIGN.CENTER
    box.paragraph_format.space_before = Pt(6)
    box.paragraph_format.space_after = Pt(2)
    r = box.add_run(f"［ 图{n}：{desc} ］")
    r.font.size = Pt(10.5)
    r.font.italic = True
    r.font.color.rgb = RGBColor(0x80, 0x80, 0x80)
    _set_east_asian(r, "宋体")
    _border(box)
    cap = doc.add_paragraph(style="Normal")
    cap.alignment = ALIGN.CENTER
    cap.paragraph_format.space_after = Pt(10)
    cr = cap.add_run(f"图{n} {caption}")
    cr.font.size = Pt(10.5)
    cr.font.bold = True
    _set_east_asian(cr, "宋体")
    return n

def make_table(headers, rows):
    t = doc.add_table(rows=1, cols=len(headers))
    t.style = "Normal Table"
    t.alignment = 1  # center
    # grid borders
    tblPr = t._tbl.tblPr
    borders = OxmlElement('w:tblBorders')
    for edge in ('top', 'left', 'bottom', 'right', 'insideH', 'insideV'):
        e = OxmlElement('w:' + edge)
        e.set(qn('w:val'), 'single'); e.set(qn('w:sz'), '4')
        e.set(qn('w:space'), '0'); e.set(qn('w:color'), '808080')
        borders.append(e)
    tblPr.append(borders)
    hdr = t.rows[0].cells
    for i, htext in enumerate(headers):
        hdr[i].text = ""
        rp = hdr[i].paragraphs[0]
        rp.alignment = ALIGN.CENTER
        run = rp.add_run(htext)
        run.font.bold = True
        run.font.size = Pt(10.5)
        _set_east_asian(run, "宋体")
    for row in rows:
        cells = t.add_row().cells
        for i, val in enumerate(row):
            cells[i].text = ""
            cp = cells[i].paragraphs[0]
            cp.alignment = ALIGN.CENTER
            run = cp.add_run(str(val))
            run.font.size = Pt(10.5)
            _set_east_asian(run, "宋体")
    doc.add_paragraph().paragraph_format.space_after = Pt(2)
    return t

def insert_toc():
    p = doc.add_paragraph()
    run = p.add_run()
    fld_begin = OxmlElement('w:fldChar'); fld_begin.set(qn('w:fldCharType'), 'begin')
    instr = OxmlElement('w:instrText'); instr.set(qn('xml:space'), 'preserve')
    instr.text = 'TOC \\o "1-3" \\h \\z \\u'
    fld_sep = OxmlElement('w:fldChar'); fld_sep.set(qn('w:fldCharType'), 'separate')
    hint = OxmlElement('w:t'); hint.text = "请在 Word 中右键此处选择“更新域”以生成目录页码。"
    fld_end = OxmlElement('w:fldChar'); fld_end.set(qn('w:fldCharType'), 'end')
    run._r.append(fld_begin); run._r.append(instr); run._r.append(fld_sep)
    run._r.append(hint); run._r.append(fld_end)
    return p

# ============================================================
#  CONTENT
# ============================================================

# ---------- 封面 ----------
for _ in range(4):
    para()
para("课 程 设 计 报 告", align=ALIGN.CENTER, size=22, bold=True, font="SimHei")
for _ in range(6):
    para()
para("设计题目：MazeGame——算法驱动的迷宫探险游戏的设计与实现",
     align=ALIGN.CENTER, size=14, bold=True, font="SimHei")
para()
para("班    级：人工智能2403", align=ALIGN.CENTER, size=14)
para("组长学号：20245616", align=ALIGN.CENTER, size=14)
para("组长姓名：刘禹豪", align=ALIGN.CENTER, size=14)
para("主    笔：刘禹豪", align=ALIGN.CENTER, size=14)
para("设计时间：2026年7月", align=ALIGN.CENTER, size=14)
page_break()

# ---------- 设计分工 ----------
h1("设计分工")
body_p("组长（刘禹豪，20245616）分工：负责 Maze 抽象基类与迷宫数据结构（CellType 枚举、"
       "Step 快照）设计、回溯法(DFS)与贪心(MST/随机化 Kruskal)两种生成算法的核心实现、"
       "MazeGridWidget 自绘渲染引擎、迷宫生成页与多算法对比页开发，以及系统集成与整体调试。")
body_p("组员1（祁震淼，20245627）分工：负责 MazeManager 单例数据中枢设计、树形动态规划最优"
       "资源路径算法（calculateOptimalPath）、Boss 战斗策略的状态空间搜索求解"
       "（calculateOptimalStrategy）与 BossBattleWidget 实时战斗组件、DP 资源页与 Boss "
       "配置页开发。")
body_p("组员2（李益同，20245601）分工：负责分治法与分支限界(BFS)两种生成算法实现、"
       "交互式游玩页（玩家移动、战争迷雾、AI 寻路）开发、MainWindow 多页面导航框架、"
       "以及迷宫连通性判定与路径分析等公共工具函数。")
page_break()

# ---------- 摘要 ----------
h1("摘  要")
body_p("本课程设计项目“MazeGame——算法驱动的迷宫探险游戏”，使用 C++17 语言与 Qt 6 框架，"
       "采用面向对象的设计思想，构建了一个集迷宫生成、路径规划、策略求解与交互游玩于一体的"
       "算法可视化游戏系统。系统采用分层架构：UI 层负责页面路由与交互，MazeManager 单例作为"
       "全局数据中枢，Maze 抽象基类统一四种生成算法的接口，MazeGridWidget 重写 paintEvent "
       "以 QPainter 自绘网格。迷宫生成模块实现了回溯法(DFS)、贪心(随机化 Kruskal+并查集)、"
       "分治法和分支限界(随机生长树)四种算法，并通过 Step 快照机制配合 QTimer 实现生成过程的"
       "逐帧动画回放与多算法指标对比。路径规划模块利用迷宫为树的性质做树形动态规划，经 BFS "
       "建树、标记主干道后一趟后序遍历即求出金币收益最大的最优路径；Boss 战斗模块将“当前 "
       "Boss、剩余血量、技能冷却”编码为状态做状态空间 BFS，配合乐观下界剪枝求出击败多个 Boss "
       "的最少回合技能序列。"
       "游玩模块支持 WASD 移动、战争迷雾、金币/陷阱结算、两种 AI 自动寻路以及回合制 Boss 实时"
       "战斗。整个项目仅依赖 Qt 与 C++ 标准库，模块划分清晰，体现了从经典算法到可交互软件系统"
       "的完整设计与实现流程。")
para("关键词：迷宫生成；深度优先搜索；最小生成树；并查集；分治法；动态规划；分支限界；Qt；QPainter",
     align=ALIGN.CENTER, font="KaiTi", size=12)
page_break()

# ---------- 目录 ----------
h1("目  录")
insert_toc()
page_break()

# ---------- 第一章 概述 ----------
h1("第一章 概述")
body_p("迷宫的生成与求解是数据结构与算法课程中的经典综合性问题，它将图论、搜索、贪心、"
       "分治、动态规划等多种算法思想融于一体，同时又具有直观的可视化效果，非常适合作为"
       "算法学习与工程实践相结合的课程设计题目。")
body_p("本课程设计项目“MazeGame——算法驱动的迷宫探险游戏”，旨在通过实现一个完整的迷宫"
       "游戏系统，加深对多种经典算法的理解，并锻炼大型 GUI 程序的架构设计能力。我们使用 "
       "C++17 语言与 Qt 6 框架，采用面向对象的设计思想，实现了四种迷宫生成算法、生成过程"
       "的动画可视化、多算法对比分析、基于树形动态规划的最优资源采集路径、基于状态空间 BFS 的 "
       "Boss 战斗策略求解，以及支持键盘操作、战争迷雾和 AI 自动寻路的交互式游玩模块。")
body_p("本项目不仅覆盖了深度优先搜索、最小生成树（并查集）、分治、动态规划、分支限界等核心"
       "算法，还结合 Qt 的信号槽机制、自定义控件绘制（QPainter）和定时器动画，体现了从算法"
       "理论到可交互软件产品的完整开发流程。整个系统仅依赖 Qt 与 C++ 标准库，无其他第三方"
       "库依赖。")

# ---------- 第二章 任务及要求 ----------
h1("第二章 课程设计任务及要求")
h2("2.1 设计任务")
body_p("本课程设计的任务是设计并实现一个算法驱动的迷宫探险游戏（MazeGame），要求完成以下"
       "核心内容：")
body_p("（1）迷宫生成：实现至少三种不同思想的迷宫生成算法，本项目实现了回溯法(DFS)、"
       "贪心(MST/随机化 Kruskal)、分治法、分支限界(BFS/随机生长树)共四种算法，并统一在同一"
       "抽象基类下，便于扩展与对比。")
body_p("（2）生成过程可视化：记录算法每一步对网格的修改，支持以动画形式逐帧回放迷宫的生成"
       "过程，并提供单步、自动播放和进度拖动等控制方式。")
body_p("（3）多算法对比分析：对四种算法生成的迷宫，从连通性、是否唯一通路、路径长度、平均"
       "分支度等指标进行量化对比，并支持缩略图预览与最佳迷宫选择。")
body_p("（4）最优资源路径：在带金币（加分）和陷阱（扣分）的迷宫中，使用动态规划计算从起点"
       "到终点收益最大的路径，并将 DP 值表与最优路径可视化叠加显示。")
body_p("（5）Boss 战斗策略求解：给定需依次击败的多个 Boss 血量与若干带冷却的技能，使用状态"
       "空间 BFS 求解击败全部 Boss 所需的最少回合数及对应的技能释放序列。")
body_p("（6）交互式游玩：玩家可用键盘在迷宫中移动，支持战争迷雾、金币/陷阱结算、生命值管理、"
       "AI 自动寻路（资源优先与最短路两种模式），到达终点触发回合制 Boss 战斗。")
h2("2.2 设计要求")
body_p("（1）开发语言：使用 C++ 语言与 Qt 框架实现，采用面向对象的程序设计方法。")
body_p("（2）代码规范：程序结构清晰，模块划分合理，命名规范统一，关键逻辑有注释说明。")
body_p("（3）运行方式：以多页面图形界面运行，各功能模块相互独立又通过统一的数据中枢联动，"
       "算法过程可分步执行并实时可视化。")
body_p("（4）测试要求：提供不同尺寸与参数的迷宫用例，验证各算法的正确性与连通性。")
body_p("（5）文档要求：提交完整的课程设计报告，包含系统设计、模块实现、运行效果与个人心得。")
page_break()

# ---------- 第三章 系统总体设计 ----------
h1("第三章 系统总体设计")

h2("3.1 系统分层架构")
body_p("MazeGame 采用清晰的分层架构，将界面、数据、算法与渲染解耦，各层职责如下：")
body_p("（1）UI 层（MainWindow 与各 page_* 页面）：负责页面路由、用户交互与参数输入，并通过 "
       "QTimer 驱动算法过程的逐帧动画回放。")
body_p("（2）数据中枢（MazeManager 单例）：作为全局唯一的数据仓库，持有四套迷宫对象、DP 计算"
       "结果、Boss 配置与结果以及玩家状态，并以 Qt 信号通知界面刷新；它本身不执行算法。")
body_p("（3）算法抽象层（Maze 基类）：四种生成算法均继承该基类，统一对外提供 generate() 与 "
       "algorithmName() 接口，实现多态调度。")
body_p("（4）渲染层（MazeGridWidget）：自定义 QWidget，重写 paintEvent，依据底层网格的 "
       "CellType 直接用 QPainter 填充像素网格，性能高且与算法逻辑完全分离。")
figure("MazeGame 系统分层架构图（UI 层 / 数据中枢 / 算法抽象层 / 渲染层）", "系统分层架构")

h2("3.2 迷宫数据结构设计")
body_p("迷宫网格采用二维枚举矩阵存储，每个格子的状态由 CellType 枚举表示，共七种取值。"
       "为支持生成过程的动画回放，算法每执行一步都会将当前整张网格拷贝为一个 Step 快照，"
       "连同文字说明一起存入步骤序列。核心数据结构定义如下：")
code_block([
    "enum CellType {",
    "    Wall  = 0,   // 墙",
    "    Path  = 1,   // 通路",
    "    Start = 2,   // 起点",
    "    End   = 3,   // 终点",
    "    Coin  = 4,   // 金币（加分）",
    "    Trap  = 5,   // 陷阱（扣分）",
    "    Boss  = 6    // Boss",
    "};",
    "",
    "struct Step {",
    "    int row, col;            // 本步修改的格子",
    "    QString description;     // 步骤文字说明",
    "    // 当前整张网格的拷贝，用于动画回放",
    "    QVector<QVector<CellType>> gridSnapshot;",
    "};",
])
body_p("CellType 各取值的含义如下表所示：")
make_table(["枚举值", "数值", "含义", "渲染颜色"], [
    ["Wall", "0", "墙体，不可通行", "棕色 #8B7355"],
    ["Path", "1", "通路，可通行", "米色 #F5E6CA"],
    ["Start", "2", "迷宫起点", "绿色 #00FF00"],
    ["End", "3", "迷宫终点", "红色 #FF0000"],
    ["Coin", "4", "金币，拾取加分", "金色 #FFD700"],
    ["Trap", "5", "陷阱，触发扣分", "紫色 #8B00FF"],
    ["Boss", "6", "Boss 所在格", "红色 #FF0000"],
])

h2("3.3 Maze 抽象基类设计")
body_p("Maze 是所有迷宫生成算法的抽象基类，利用纯虚函数保证多态性，隐藏各算法的实现细节。"
       "基类还封装了连通性判定、唯一通路判定、最短路径长度计算、平均分支度统计以及序列化等"
       "公共工具方法，供对比分析与持久化复用。核心接口如下：")
code_block([
    "class Maze {",
    "public:",
    "    virtual void generate(int size, int coinCount,",
    "                          int trapCount) = 0;   // 生成迷宫",
    "    virtual QString algorithmName() const = 0;   // 算法名称",
    "",
    "    bool isConnected() const;        // 起点终点是否连通(BFS)",
    "    bool hasUniquePath() const;      // 是否为唯一通路(树)",
    "    int  computePathLength() const;  // 起点到终点最短步数",
    "    int  countBranches() const;      // 平均分支度",
    "    QVector<QVector<CellType>> grid() const;",
    "    QVector<Step> steps() const;     // 生成步骤序列",
    "protected:",
    "    int m_size;",
    "    QVector<QVector<CellType>> m_grid;",
    "    QPoint m_start, m_end;",
    "    QVector<QPoint> m_coins, m_traps;",
    "    QVector<Step> m_steps;",
    "};",
])

h2("3.4 MazeManager 单例数据中枢设计")
body_p("MazeManager 采用单例模式，是连接界面与算法的全局数据中枢。它持有一个长度为 4 的迷宫"
       "指针数组（对应四种算法）、DP 结果、Boss 配置与结果，以及玩家的生命值、金币和坐标等"
       "状态。当数据发生变化时，通过 Qt 信号（如 mazeGenerated、dpCompleted、bossCalculated）"
       "通知各页面更新显示。需要强调的是，它仅承担数据存储与通知职责，不包含任何定时器或算法"
       "逻辑。核心定义如下：")
code_block([
    "class MazeManager : public QObject {",
    "    Q_OBJECT",
    "public:",
    "    static MazeManager* instance();          // 全局单例",
    "    void  setMaze(int index, Maze *maze);",
    "    Maze* getMaze(int index);",
    "    Maze* getBestMaze();",
    "    // DP 结果 / Boss 配置与结果 / 玩家状态 的存取 ...",
    "signals:",
    "    void mazeGenerated(int index);",
    "    void dpCompleted();",
    "    void bossCalculated();",
    "private:",
    "    Maze *m_mazeList[4];",
    "    static MazeManager *s_instance;",
    "    int m_playerHP;   // 初始 50",
    "};",
])

h2("3.5 渲染层 MazeGridWidget 设计")
body_p("为支持大尺寸迷宫的高效绘制和生成动画，渲染层摒弃了用大量子控件拼装网格的方式，转而"
       "继承 QWidget 并重写 paintEvent，用单个 QPainter 按 CellType 直接填充每个格子，并自动"
       "居中与等比缩放。控件支持四种绘制模式以适配不同页面需求：")
code_block([
    "enum DrawMode { NormalMode, DPMode, PlayMode, ThumbnailMode };",
    "",
    "void MazeGridWidget::paintEvent(QPaintEvent*) {",
    "    QPainter painter(this);",
    "    int n = m_maze->size();",
    "    int side = qMin(width()/n, height()/n); // 等比缩放",
    "    switch (m_drawMode) {",
    "    case ThumbnailMode: drawThumbnail(...); break; // 对比缩略图",
    "    case PlayMode:      drawPlay(...);      break; // 含战争迷雾",
    "    default:            drawNormal(...);    break; // 生成/ DP",
    "    }",
    "}",
])

h2("3.6 应用导航与页面结构")
body_p("MainWindow 使用 QStackedWidget 作为页面容器，配合左侧 QListWidget 导航栏，管理首页、"
       "迷宫生成、多算法对比、DP 资源、Boss 配置与交互游玩共六个页面。各页面通过发射 "
       "navigateTo(int) 信号请求切换，MainWindow 的 switchPage() 槽统一调用 setCurrentIndex() "
       "完成跳转，实现了界面与业务逻辑的松耦合。")
page_break()

# ---------- 第四章 迷宫生成算法设计 ----------
h1("第四章 迷宫生成算法设计")
body_p("本章介绍四种迷宫生成算法的设计与实现。四种算法均继承自 Maze 抽象基类，重写 "
       "generate() 接口，可在生成页与对比页中并排切换观察。所有算法在生成过程中都通过 "
       "addStep() 记录网格快照，为后续的动画回放提供数据。")

h2("4.1 回溯法（DFS）")
h3("4.1.1 算法原理")
body_p("回溯法是生成迷宫最经典的算法。它从某一起始格出发，随机选择一个未访问的相邻格，"
       "打通两格之间的墙并递归前进；当当前格的四周都已访问时则回溯到上一格，直到所有格"
       "都被访问。该算法生成的迷宫主干道较长、分支较少，适合需要较长寻路的解谜场景。")
h3("4.1.2 核心实现")
body_p("本项目中迷宫格点布置在奇数坐标上，相邻两格相距 2，中间的偶数坐标即为待打通的墙。"
       "需要特别说明的是，本实现直接使用函数递归（即借助系统调用栈）完成回溯，并未手动维护"
       "显式栈；“打通墙壁”也只是将对应格子的 CellType 由 Wall 改为 Path，不涉及任何位运算。"
       "核心代码如下：")
code_block([
    "void MazeBacktrack::dfs(int row, int col) {",
    "    m_grid[row][col] = Path;",
    "    addStep(row, col, \"DFS: visit\");",
    "    int dirs[4][2]  = {{-2,0},{2,0},{0,-2},{0,2}};",
    "    int walls[4][2] = {{-1,0},{1,0},{0,-1},{0,1}};",
    "    // 随机打乱四个方向的访问顺序 order ...",
    "    for (int d : order) {",
    "        int nr = row + dirs[d][0], nc = col + dirs[d][1];",
    "        if (inBounds(nr,nc) && m_grid[nr][nc] == Wall) {",
    "            m_grid[wr][wc] = Path;  // 打通中间的墙",
    "            dfs(nr, nc);            // 递归前进（系统栈回溯）",
    "        }",
    "    }",
    "}",
])

h2("4.2 贪心法（随机化 Kruskal + 并查集）")
h3("4.2.1 图论建模")
body_p("贪心法将迷宫生成转化为最小生成树问题：把每个奇坐标格看作图的一个节点，相邻两格之间"
       "的墙看作连接它们的边。先收集所有内墙作为边集合并随机打乱，再依次取出每条边——若边两侧"
       "的格子尚不连通（属于不同集合），则拆除该墙并将两个集合合并。最终得到一棵生成树，对应"
       "一个无环连通的迷宫。该算法生成的迷宫分支多、路径短，更像蛛网，随机性强。")
h3("4.2.2 并查集实现")
body_p("连通性判定与合并采用并查集（Disjoint Set Union）。本项目中 find/unite 以带路径压缩的 "
       "lambda 形式内联在 generateRandomizedKruskal() 中，而非独立的类。核心代码如下：")
code_block([
    "QVector<int> parent(cellRows * cellCols);",
    "for (int i = 0; i < parent.size(); ++i) parent[i] = i;",
    "",
    "auto find = [&](int x) -> int {       // 带路径压缩",
    "    while (parent[x] != x) {",
    "        parent[x] = parent[parent[x]];",
    "        x = parent[x];",
    "    }",
    "    return x;",
    "};",
    "// 边已随机打乱，依次处理",
    "for (const Edge &e : edges) {",
    "    if (find(id1) != find(id2)) {     // 两侧不连通",
    "        unite(id1, id2);",
    "        m_grid[e.wr][e.wc] = Path;    // 拆墙",
    "    }",
    "}",
])

h2("4.3 分治法")
body_p("分治法采用“递归切墙”的思路。初始时整个内部区域全部连通，算法在区域内选择一条偶数"
       "索引的行或列建一道墙，并在墙上的某个奇数位置留下一个缺口保证连通，然后对墙两侧的子"
       "区域递归执行同样的操作，直到子区域小到无法再分。该算法生成的迷宫区域规整、走廊感强。"
       "核心代码如下：")
code_block([
    "void MazeDivideConquer::divide(",
    "        int r1, int c1, int r2, int c2) {",
    "    // 在偶数索引处建墙，在奇数索引处留通道缺口",
    "    for (int c = c1; c <= c2; ++c)",
    "        m_grid[wallRow][c] = Wall;",
    "    m_grid[wallRow][gapCol] = Path;     // 缺口",
    "    divide(r1, c1, wallRow - 1, c2);    // 递归上半区",
    "    divide(wallRow + 1, c1, r2, c2);    // 递归下半区",
    "}",
])

h2("4.4 分支限界法（随机生长树）")
body_p("分支限界法采用基于前沿集合（frontier）的随机生长树策略，思想类似 Prim 算法。算法维护"
       "一个前沿格集合，每次从中随机取出一个格子，向其某个随机的未访问邻居扩展、打通中间墙并"
       "把新格加入前沿，如此反复直到前沿为空。由于每次扩展点随机选取，生成的迷宫兼具一定的"
       "主干与分支。核心代码如下：")
code_block([
    "void MazeBranchBound::bfsGenerate() {",
    "    frontier.append(QPoint(1, 1));",
    "    while (!frontier.isEmpty()) {",
    "        int idx = rand() % frontier.size();  // 随机前沿格",
    "        // 取一个随机未访问邻居 cell 并打通",
    "        m_grid[wr][wc]            = Path;",
    "        m_grid[cell.x()][cell.y()] = Path;",
    "        frontier.append(cell);",
    "    }",
    "}",
])

h2("4.5 生成动画与可视化")
body_p("四种算法在执行时都会在每个关键步骤调用基类的 addStep()，将当前整张网格连同文字说明"
       "保存为一个 Step 快照。迷宫生成页用一个间隔 500ms 的 QTimer 驱动回放：定时器每次触发就"
       "把当前步骤号加一，并调用 MazeGridWidget::setCurrentStep() 渲染对应快照，同时同步更新"
       "进度滑块与步骤说明文字。页面还提供首步、上一步、下一步、末步以及拖动进度条等多种控制"
       "方式，便于逐步观察算法的生成细节。")
figure("迷宫生成页：算法生成过程的逐帧动画与进度控制", "迷宫生成动画界面")

h2("4.6 多算法对比分析")
body_p("多算法对比页从四个维度对生成的迷宫进行量化分析，所用指标均由 Maze 基类的工具方法计算："
       "isConnected() 用 BFS 判断起点与终点是否连通；hasUniquePath() 通过比较节点数与边数判断"
       "迷宫是否为树（唯一通路）；computePathLength() 用 BFS 求起点到终点的最短步数；"
       "countBranches() 统计通路格的平均可走方向数（分支度）。四种算法的理论复杂度对比如下表：")
make_table(["算法", "时间复杂度", "空间复杂度", "迷宫特征"], [
    ["回溯法(DFS)", "O(n²)", "O(n²)", "主干长、分支少"],
    ["贪心(MST)", "O(n²·α)", "O(n²)", "分支多、路径短"],
    ["分治法", "O(n²)", "O(n²)", "区域规整、走廊感强"],
    ["分支限界(BFS)", "O(n²)", "O(n²)", "随机生长、主干分支兼有"],
])
body_p("对比页同时以缩略图（ThumbnailMode）并排展示四种迷宫，并支持点击查看大图详情、选择"
       "“最佳迷宫”供后续游玩使用。")
figure("多算法对比页：四种迷宫的指标对比表与缩略图", "多算法对比界面")
page_break()

# ---------- 第五章 路径规划与游戏逻辑设计 ----------
h1("第五章 路径规划与游戏逻辑设计")
body_p("本章介绍建立在迷宫之上的高层算法与交互逻辑，包括基于树形动态规划的最优资源路径、基于"
       "状态空间 BFS 的 Boss 战斗策略，以及交互式游玩与实时战斗模块。")

h2("5.1 动态规划最优资源路径")
h3("5.1.1 问题建模")
body_p("在带金币（加分）和陷阱（扣分）的迷宫中，需要求出从起点到终点收益最大的路径。需要强调"
       "的是，本问题并非教科书上“只能向右或向下移动”的经典网格 DP——迷宫中存在墙壁，起点与"
       "终点也不一定位于对角，玩家可向四个方向移动。观察到本项目的迷宫是一棵树（完美迷宫、"
       "无环连通），起点到终点的路径唯一（称为“主干道”），其余分支是可进可退的侧枝。因此可以"
       "利用这一树形结构做树形动态规划：以起点为根，每个子树的最优净收益可由其子节点的最优净"
       "收益合并得到，而无需套用 dp[i][j]=grid[i][j]+max(上,左) 的网格递推式。")
h3("5.1.2 算法实现")
body_p("算法（calculateOptimalPath）分四步完成。第一步，从起点做 BFS 建树，记录每个格子的深度 "
       "depth、父节点 parent 以及 BFS 的访问序 bfsOrder。第二步，从终点沿 parent 指针回溯到"
       "起点，标记出唯一的主干道 onMainPath。第三步，按 bfsOrder 逆序（叶子→根）做一趟后序"
       "遍历，为每个格子计算以它为根的子树的最优净收益 bestVal：先取本格自身价值（金币加分、"
       "陷阱扣分、否则为 0），再逐个考察其子节点（深度更大的相邻格）——若子节点在主干道上则"
       "必须计入其 bestVal（不经过它无法到达终点），若子节点是侧枝则仅当其 bestVal>0 时才计入"
       "（净收益为正的岔路才值得绕行，否则不进）。第四步，从起点沿主干道行走重构路径，并在每个"
       "分叉处递归进入所有正收益侧枝再返回。最终 result.maxValue 即为起点处的 bestVal，也就是"
       "整棵树的最优净收益。全过程只做一趟后序遍历，不存在多趟松弛，也不需要 prev 前驱表或"
       "距离守卫。核心代码如下：")
code_block([
    "// 1) BFS 建树：求 depth[][]、parent[][]、访问序 bfsOrder",
    "// 2) 从终点沿 parent 回溯，标记主干道 onMainPath[][]",
    "// 3) 按 bfsOrder 逆序做后序遍历（叶子→根）",
    "for (int idx = bfsOrder.size()-1; idx >= 0; --idx) {",
    "    auto [r,c] = bfsOrder[idx];",
    "    int cellVal = (grid[r][c]==Coin)? coinValue :",
    "                  (grid[r][c]==Trap)? trapValue : 0;",
    "    bestVal[r][c] = cellVal;",
    "    for (每个子节点 (nr,nc): depth 更大) {",
    "        if (onMainPath[nr][nc])      // 主干道必经",
    "            bestVal[r][c] += bestVal[nr][nc];",
    "        else if (bestVal[nr][nc] > 0) // 侧枝仅正收益才进",
    "            bestVal[r][c] += bestVal[nr][nc];",
    "    }",
    "}",
    "result.maxValue = bestVal[起点];  // 整棵树最优净收益",
])
body_p("DP 资源页提供金币价值与陷阱损失两个可调参数，计算完成后将整张 dp 值表与最优路径叠加"
       "渲染在迷宫上（DPMode），并支持单步、自动播放（300ms 定时器）和路径导航等演示方式。")
figure("DP 资源页：dp 值表与最优收益路径的叠加可视化", "动态规划资源路径界面")

h2("5.2 Boss 战斗策略——状态空间 BFS")
h3("5.2.1 状态建模")
body_p("Boss 战斗策略求解的目标是：给定一串需要依次击败的 Boss 血量与若干带冷却的技能，求出"
       "击败全部 Boss 所需的最少回合数及对应的技能释放序列。本项目用状态空间 BFS（宽度优先"
       "搜索）求解。每个状态由三部分刻画：当前正在打第几个 Boss（bi）、该 Boss 的剩余血量"
       "（hp），以及所有技能的冷却情况（cd[]）。其中冷却情况用混合进制编码为一个整数——技能 i "
       "以 (maxCD[i]+1) 为进制位贡献 cd[i]；随后再将 (bi, hp, cd) 三者打包成一维状态键，便于"
       "以数组记录到每个状态的最短回合数。多个 Boss 依次击败：某个 Boss 血量归零后即切换到"
       "下一个 Boss 的满血状态，全部击败即为终止。核心逻辑如下：")
code_block([
    "// 状态 = (第几个Boss bi, 该Boss剩余血量 hp, 各技能冷却 cd[])",
    "// 冷却混合进制编码为整数；状态键打包 (bi,hp,cd) 为一维下标",
    "int startKey = mkey(0, bossHPs[0], /*冷却全0*/ 0);",
    "dist[startKey] = 0; q.push(startKey);",
    "while (!q.empty()) {",
    "    int key = q.front(); q.pop();",
    "    auto [bi, hp, cd] = 解包(key);  int r = dist[key];",
    "    // 乐观下界剪枝：剩余总血量 / 最大伤害",
    "    if (r + ceil(remainHP / maxDmg) >= minRounds) continue;",
    "    for (每个冷却就绪的技能 si) {",
    "        int nh = hp - dmg[si];        // 造成伤害",
    "        int ncd = tick(cd, si);       // 推进冷却一回合",
    "        int nbi = bi;",
    "        if (nh <= 0) {                // 当前Boss被击败",
    "            if (bi+1 >= N) { minRounds = min(minRounds, r+1); continue; }",
    "            nbi = bi+1; nh = bossHPs[nbi]; // 换下一个Boss",
    "        }",
    "        if (r+1 < dist[nkey]) { dist[nkey]=r+1; q.push(nkey); }",
    "    }",
    "}",
])
h3("5.2.2 下界剪枝与最优解")
body_p("由于每次释放技能恰好推进一个回合（转移权重均为 1），从初始状态出发的先进先出 BFS 天然"
       "按回合数递增地扩展状态，因此第一次到达“全部 Boss 被击败”的状态时对应的回合数即为最少"
       "回合数，等价于状态图上的最短路。为提高效率，算法引入乐观下界剪枝：若当前回合数加上"
       "“剩余总血量 / 最大单次伤害”的向上取整（即最理想情况下仍需的回合数）已不小于当前已知最"
       "优解，则该状态不可能更优，直接跳过。最优技能序列则通过回溯每个状态记录的 prevKey 与 "
       "prevSkill 复原。该方法的状态数上界为 O(N·H·∏(cd_i+1))（N 为 Boss 数、H 为最大血量），"
       "是关于状态规模的多项式复杂度，避免了朴素穷举所有技能释放序列的指数级开销。")
figure("Boss 配置页：技能配置与最优策略（最少回合数及技能序列）", "Boss 战斗策略界面")

h2("5.3 交互式游玩")
body_p("交互式游玩页（page_play_test）将所选迷宫加载为可操作的关卡。玩家初始生命值为 50，"
       "可通过 W/A/S/D 键或方向按钮在迷宫中移动：踩到金币格则金币增加并将该格变为通路，踩到"
       "陷阱格则扣除金币，到达终点/Boss 格则触发战斗。页面支持战争迷雾（仅显示已探索区域，并可"
       "临时全图显示 3 秒）。此外还提供两种 AI 自动寻路：资源优先模式以 BFS 主路径为骨架、用 DFS "
       "探索含金币的支路以最大化收益；最短路模式则直接用 BFS 求最短路径。AI 行走由 500ms 定时器"
       "逐步驱动，玩家状态统一由 MazeManager 维护。")
figure("交互游玩页：玩家移动、战争迷雾与金币/陷阱结算", "交互式游玩界面")

h2("5.4 实时 Boss 战斗")
body_p("到达终点后弹出 Boss 战斗对话框，由 BossBattleWidget 承载回合制实时战斗。该组件根据 "
       "MazeManager 中保存的 Boss 配置重建技能按钮，玩家点击技能造成伤害并进入冷却，随后 Boss "
       "反击（伤害含随机扰动），每回合所有技能冷却递减。战斗结束有三种结果并通过信号通知主页面："
       "Boss 血量归零则胜利（battleWon）；玩家血量归零时若金币充足可付费复活（battleLost），"
       "否则游戏结束（gameOver）；回合数耗尽同样判负。复活仅恢复玩家血量与冷却，Boss 血量保留。")
figure("Boss 战斗组件：血条、技能冷却与战斗日志", "实时 Boss 战斗界面")
page_break()

# ---------- 第六章 结论 ----------
h1("第六章 结论")
body_p("本课程设计项目成功实现了一个算法驱动的迷宫探险游戏 MazeGame，覆盖了迷宫生成、路径"
       "规划、策略求解与交互游玩的完整功能。项目以 Maze 抽象基类统一四种生成算法，以 "
       "MazeManager 单例作为数据中枢，以 MazeGridWidget 自绘渲染层完成高效绘制，整体架构清晰、"
       "模块解耦。")
body_p("在算法实现方面，迷宫生成模块实现了回溯法(DFS)、贪心(随机化 Kruskal+并查集)、分治法和"
       "分支限界(随机生长树)四种算法，并通过 Step 快照配合 QTimer 实现了生成过程的逐帧动画与"
       "多算法量化对比。路径规划模块利用迷宫的树形结构做树形动态规划，一趟后序遍历求最优收益"
       "路径；Boss 战斗模块以状态空间 BFS 配合乐观下界剪枝求最少回合策略。游玩模块实现了键盘移动、"
       "战争迷雾、金币/陷阱结算、两种 AI 自动寻路以及回合制实时战斗，形成了完整的游戏闭环。")
body_p("在工程实践方面，系统采用面向对象设计与 Qt 信号槽机制，各模块通过标准化的数据结构和"
       "单例中枢进行通信，降低了耦合度；自定义控件与定时器动画的结合，使抽象的算法过程得以"
       "直观呈现。整个项目仅依赖 Qt 与 C++ 标准库，体现了团队对多种经典算法的理解和综合运用"
       "能力。")
body_p("当然，本项目也存在一些可改进之处。首先，动态规划求最优路径的树形 DP 实现依赖迷宫为"
       "树（唯一通路）这一前提，对于含环的复杂迷宫其最优性保证有限。其次，系统尚未提供图形化的"
       "关卡编辑与存档功能，迷宫参数调整也较为基础。此外，Boss 战斗的数值平衡和 AI 寻路策略仍有"
       "优化空间。未来可以引入更通用的最短/最优路径算法（如 A* 或 Dijkstra）、增加关卡编辑器，"
       "并完善游戏性设计。")
body_p("总体而言，本次课程设计达到了预期的学习目标。通过从零构建一个融合多种算法的可交互游戏"
       "系统，团队成员深入理解了搜索、贪心、分治、动态规划、分支限界等算法的原理与实现，也积累了"
       "Qt 图形界面程序的架构设计与开发经验。")

# ---------- 参考文献 ----------
h1("参考文献")
for ref in [
    "[1] 严蔚敏, 吴伟民. 数据结构（C语言版）[M]. 北京: 清华大学出版社, 2007.",
    "[2] Thomas H. Cormen, Charles E. Leiserson, Ronald L. Rivest, Clifford Stein. "
        "算法导论（第3版）[M]. 北京: 机械工业出版社, 2013.",
    "[3] 王红梅, 胡明. 算法设计与分析（第2版）[M]. 北京: 清华大学出版社, 2013.",
    "[4] Jasmin Blanchette, Mark Summerfield. C++ GUI Qt 4 编程（第二版）[M]. "
        "北京: 电子工业出版社, 2008.",
    "[5] The Qt Company. Qt 6 Documentation [EB/OL]. https://doc.qt.io/qt-6/, 2024.",
    "[6] Robert Sedgewick, Kevin Wayne. Algorithms (4th Edition) [M]. "
        "Addison-Wesley, 2011.",
    "[7] Walter D. Pullen. Think Labyrinth: Maze Algorithms [EB/OL]. "
        "http://www.astrolog.org/labyrnth/algrithm.htm, 2023.",
]:
    p = doc.add_paragraph(style="Normal")
    p.alignment = ALIGN.JUSTIFY
    r = p.add_run(ref)
    r.font.size = Pt(10.5)
    _set_east_asian(r, "宋体")
page_break()

# ---------- 收获、体会和建议 ----------
h1("收获、体会和建议")

h2("刘禹豪（34%）——收获与体会")
body_p("作为组长，我主要负责 Maze 抽象基类与数据结构设计、回溯法和贪心法两种生成算法的实现、"
       "MazeGridWidget 渲染引擎以及系统集成。在设计抽象基类时，我深刻体会到“面向接口编程”的"
       "价值——把四种算法各异的生成逻辑统一到一个 generate() 纯虚接口之下，使得上层界面无需关心"
       "具体算法，极大降低了耦合度。")
body_p("在实现回溯法时，最初我也曾纠结于是否要手动维护一个显式栈来模拟回溯，后来发现直接利用"
       "函数递归借助系统调用栈反而更简洁清晰；而贪心法中并查集的路径压缩、随机化边的洗牌处理，"
       "都让我把课堂上的最小生成树理论真正落到了代码里。渲染层的实现则让我认识到，面对大量重复"
       "图元时，用 QPainter 直接自绘远比堆叠子控件高效。")
body_p("通过这次课设，我不仅巩固了算法知识，更提升了大型 GUI 程序的架构设计能力和团队协作、"
       "代码集成的工程经验。")

h2("祁震淼（33%）——收获与体会")
body_p("我主要负责 MazeManager 单例数据中枢、树形动态规划最优资源路径以及 Boss 战斗的状态空间"
       "搜索求解。设计数据中枢的过程让我体会到，在多页面的 GUI 程序中，用一个单例集中管理共享"
       "数据、再用信号槽通知界面刷新，能让各模块既独立又协同，是非常实用的架构模式。")
body_p("动态规划模块的实现给我的印象最深。一开始我想当然地套用经典的网格 DP 递推式，后来才发现"
       "带墙、起终点不在对角、可四向移动的迷宫根本不满足那个模型；进一步观察到迷宫其实是一棵树，"
       "起点到终点路径唯一，于是改用树形 DP：BFS 建树后按访问序逆序做一趟后序遍历，主干道子树"
       "必计入、侧枝子树仅在净收益为正时才计入。这个“从套公式到真正理解问题结构”的过程，让我对动态"
       "规划的本质有了更深刻的认识。而把 Boss 战斗建模为状态空间并用 BFS 求最短回合、再配合乐观"
       "下界剪枝，则让我直观感受到了状态编码与搜索剪枝对效率的提升。")
body_p("这次课设让我明白，算法不是孤立的模板，只有结合具体问题的约束去建模，才能写出正确而高效"
       "的代码。")

h2("李益同（33%）——收获与体会")
body_p("我主要负责分治法与分支限界两种生成算法、交互式游玩页以及 MainWindow 导航框架。实现分治法"
       "时，如何在偶数行列建墙、在奇数位置精确留出缺口以保证连通，让我对“分而治之”和边界处理有了"
       "更细致的理解；分支限界的随机生长树则让我看到了同一类“逐格扩展”思想的不同变体。")
body_p("交互游玩页的开发是我收获最大的部分。从键盘事件处理、战争迷雾的可见性管理，到两种 AI 自动"
       "寻路的实现，我把 BFS、DFS 真正用在了“玩家如何走”的实际场景里，也第一次完整地处理了定时器"
       "驱动的逐步动画。导航框架的搭建则让我熟悉了 QStackedWidget 与信号槽配合的多页面管理方式。")
body_p("通过这次课设，我对算法的实际应用和 Qt 交互程序的开发流程都建立了系统的认识，也更加体会到"
       "团队分工与接口约定的重要性。")

h2("建议")
body_p("基于本次课程设计的实践体会，我们提出以下几点建议：")
body_p("（1）增强路径规划的通用性：建议引入 A* 或 Dijkstra 等更通用的最优路径算法，以更好地支持"
       "含环的复杂迷宫，而不局限于树形迷宫上的树形 DP。")
body_p("（2）增加关卡编辑与存档功能：建议提供图形化的迷宫编辑器和关卡存档/读取功能，提升系统的"
       "可玩性与可扩展性。")
body_p("（3）完善 AI 与数值平衡：建议进一步优化 AI 自动寻路策略（如综合收益与风险的权衡），并对"
       "Boss 战斗的技能数值与复活机制做更细致的平衡。")
body_p("（4）丰富可视化与教学性：建议在算法动画中加入更多中间状态的高亮与文字解说，强化本系统"
       "作为算法教学演示工具的价值。")
body_p("（5）补充自动化测试：建议为各生成算法与路径规划模块编写单元测试，对连通性、唯一通路等"
       "性质进行自动化验证，保障系统的健壮性。")

# ---------- save ----------
doc.save(OUTPUT)
print("SAVED:", OUTPUT)
print("figures:", _fig_no[0])






