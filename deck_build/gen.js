// MazeGame 源码深度解析 — corrected deck, faithful to real source.
const pptxgen = require("pptxgenjs");
const pres = new pptxgen();
pres.layout = "LAYOUT_WIDE";        // 13.33 x 7.5
pres.author = "MazeGame";
pres.title = "MazeGame 源码深度解析";

const W = 13.33, H = 7.5;

// ---- palette (dark sci-tech) ----
const C = {
  bg:     "0B0E14",
  bgAlt:  "0D1117",
  card:   "161B22",
  card2:  "1C2330",
  line:   "30363D",
  blue:   "58A6FF",
  green:  "3FB950",
  white:  "E6EDF3",
  muted:  "8B949E",
};

// ---- syntax colors ----
const S = {
  plain:   "C9D1D9",
  keyword: "FF7B72",
  type:    "FFA657",
  func:    "D2A8FF",
  string:  "A5D6FF",
  comment: "8B949E",
  number:  "79C0FF",
  op:      "FF7B72",
};
const KEYWORDS = new Set(["class","struct","enum","public","private","protected",
  "virtual","void","int","bool","char","return","if","else","while","for","const",
  "auto","override","new","delete","true","false","nullptr","static","explicit",
  "using","namespace","double","float","unsigned","break","continue","this","operator"]);
const TYPES = new Set(["uint8_t","QObject","QString","QVector","QPoint","QPair","QSet",
  "QQueue","QTimer","QWidget","QPainter","QColor","QPaintEvent","CellType","Maze",
  "MazeManager","MazeGridWidget","MazeBacktrack","DPResult","BossResult",
  "Skill","BossConfig","Step","Edge","std","vector","QRandomGenerator","DrawMode"]);

const MONO = "Consolas";
const SANS = "Microsoft YaHei";
const HEAD = "Microsoft YaHei";

// ---- tokenize one C++ line into colored runs ----
function tokenizeLine(line) {
  const runs = [];
  // full-line comment
  const ci = line.indexOf("//");
  let code = line, trailing = null;
  if (ci >= 0) { code = line.slice(0, ci); trailing = line.slice(ci); }

  const re = /(\s+|"[^"]*"|[A-Za-z_][A-Za-z0-9_]*|\d+|::|->|[(){}\[\];,.&*=<>!+\-/|~?:])/g;
  let m, last = 0;
  while ((m = re.exec(code)) !== null) {
    if (m.index > last) runs.push({ text: code.slice(last, m.index), options: { color: S.plain } });
    const t = m[0];
    let color = S.plain;
    if (/^\s+$/.test(t)) color = S.plain;
    else if (/^"/.test(t)) color = S.string;
    else if (/^\d+$/.test(t)) color = S.number;
    else if (KEYWORDS.has(t)) color = S.keyword;
    else if (TYPES.has(t)) color = S.type;
    else if (/^[A-Za-z_]/.test(t)) {
      // function call if followed by '('
      const rest = code.slice(m.index + t.length).match(/^\s*\(/);
      color = rest ? S.func : S.plain;
    }
    else if (/^(::|->|[&*=<>!+\-/|~?:.])$/.test(t)) color = S.op;
    runs.push({ text: t, options: { color } });
    last = m.index + t.length;
  }
  if (last < code.length) runs.push({ text: code.slice(last), options: { color: S.plain } });
  if (trailing) runs.push({ text: trailing, options: { color: S.comment, italic: true } });
  if (runs.length === 0) runs.push({ text: " ", options: { color: S.plain } });
  return runs;
}

// ---- helpers ----
function bg(slide, color) { slide.background = { color: color || C.bg }; }

// dotted corner motif (repeated visual element)
function motif(slide, x, y) {
  const dot = (dx, dy, c, s) => slide.addShape(pres.shapes.OVAL,
    { x: x + dx, y: y + dy, w: s, h: s, fill: { color: c } });
  dot(0, 0, C.blue, 0.07);
  dot(0.18, 0, C.line, 0.07);
  dot(0, 0.18, C.line, 0.07);
  dot(0.18, 0.18, C.green, 0.07);
}

// slide title (no underline accent — per guidance)
function title(slide, num, text) {
  if (num) {
    slide.addText(num, { x: 0.6, y: 0.42, w: 0.9, h: 0.7, fontFace: HEAD,
      fontSize: 30, bold: true, color: C.green, align: "left", valign: "middle", margin: 0 });
  }
  slide.addText(text, { x: num ? 1.45 : 0.6, y: 0.42, w: 11, h: 0.7, fontFace: HEAD,
    fontSize: 30, bold: true, color: C.blue, align: "left", valign: "middle", margin: 0 });
}

// code block: array of code-line strings -> highlighted box (auto-height)
function codeBlock(slide, lines, o) {
  const x = o.x, y = o.y, w = o.w;
  const fs = o.fontSize || 12.5;
  const h = 0.42 + lines.length * (fs / 72 * 1.32) + 0.2;  // fit to content
  slide.addShape(pres.shapes.ROUNDED_RECTANGLE, { x, y, w, h,
    fill: { color: C.bgAlt }, line: { color: C.line, width: 1 }, rectRadius: 0.08 });
  // header dots
  ["FF5F56","FFBD2E","27C93F"].forEach((c, i) =>
    slide.addShape(pres.shapes.OVAL, { x: x + 0.18 + i * 0.18, y: y + 0.15, w: 0.1, h: 0.1, fill: { color: c } }));
  const runs = [];
  lines.forEach((ln, idx) => {
    const lr = tokenizeLine(ln);
    lr[lr.length - 1].options.breakLine = true;
    if (idx === lines.length - 1) delete lr[lr.length - 1].options.breakLine;
    runs.push(...lr);
  });
  slide.addText(runs, { x: x + 0.22, y: y + 0.42, w: w - 0.44, h: h - 0.6,
    fontFace: MONO, fontSize: fs, align: "left", valign: "top", margin: 0,
    lineSpacingMultiple: 1.06 });
}

// caption line under a code panel title
function panelTitle(slide, x, y, w, text) {
  slide.addText(text, { x, y, w, h: 0.45, fontFace: HEAD, fontSize: 17, bold: true,
    color: C.white, align: "left", valign: "middle", margin: 0 });
}
function bodyText(slide, x, y, w, h, runsOrText, fs) {
  slide.addText(runsOrText, { x, y, w, h, fontFace: SANS, fontSize: fs || 14,
    color: C.muted, align: "left", valign: "top", margin: 0, lineSpacingMultiple: 1.18 });
}

// ===== SLIDES =====
// section divider
function sectionSlide(num, zh, sub) {
  const s = pres.addSlide(); bg(s, C.bg);
  s.addShape(pres.shapes.RECTANGLE, { x: 0, y: 0, w: W, h: 0.12, fill: { color: C.blue } });
  motif(s, 11.9, 0.6);
  s.addText([
    { text: num + " ", options: { color: C.green } },
    { text: zh, options: { color: C.blue } },
  ], { x: 0.6, y: 2.7, w: 12.1, h: 1.3, fontFace: HEAD, fontSize: 48, bold: true,
    align: "center", valign: "middle", margin: 0 });
  s.addText(sub, { x: 0.6, y: 4.15, w: 12.1, h: 0.6, fontFace: SANS, fontSize: 19,
    color: "C9D1D9", align: "center", valign: "middle", margin: 0 });
  return s;
}

// --- Slide 1: title ---
{
  const s = pres.addSlide(); bg(s, C.bg);
  s.addShape(pres.shapes.RECTANGLE, { x: 0, y: 0, w: 0.16, h: H, fill: { color: C.blue } });
  motif(s, 11.9, 0.7);
  s.addText([
    { text: "MazeGame ", options: { color: C.white } },
    { text: "源码深度解析", options: { color: C.blue } },
  ], { x: 0.9, y: 2.55, w: 11.5, h: 1.4, fontFace: HEAD, fontSize: 52, bold: true,
    align: "left", valign: "middle", margin: 0 });
  s.addText("C++17 与 Qt 6 构建的迷宫生成、资源规划与 Boss 战斗算法引擎",
    { x: 0.95, y: 4.05, w: 11, h: 0.6, fontFace: SANS, fontSize: 20, color: C.muted,
      align: "left", valign: "middle", margin: 0 });
  s.addText("DFS · Kruskal · 分治 · 分支限界 · 树形 DP · 状态空间 BFS",
    { x: 0.95, y: 4.72, w: 11, h: 0.5, fontFace: MONO, fontSize: 13, color: C.green,
      align: "left", valign: "middle", margin: 0 });
}
// --- Slide 2: section 01 ---
sectionSlide("01.", "核心架构设计", "Maze 抽象基类 · MazeManager 单例 · QPainter 自绘渲染");

// --- Slide 3: architecture layers ---
{
  const s = pres.addSlide(); bg(s, C.bg);
  title(s, null, "软件架构分层模型");
  const layers = [
    ["UI 层", "MainWindow + page_*", "页面路由、参数输入；用 QTimer 驱动算法动画的逐帧回放。"],
    ["数据中枢", "MazeManager（单例）", "全局数据仓库:持有 4 个迷宫、DP 结果、Boss 配置与玩家状态,以 Qt 信号通知 UI。"],
    ["算法抽象层", "Maze（基类）", "四种生成算法继承它,统一 generate() / algorithmName() 接口。"],
    ["渲染层", "MazeGridWidget", "自定义 QWidget,重写 paintEvent,用 QPainter 按 CellType 填充网格。"],
  ];
  let y = 1.7;
  layers.forEach((L, i) => {
    s.addShape(pres.shapes.RECTANGLE, { x: 0.6, y, w: 12.1, h: 1.15, fill: { color: C.card }, line: { color: C.line, width: 1 } });
    s.addShape(pres.shapes.RECTANGLE, { x: 0.6, y, w: 0.09, h: 1.15, fill: { color: i % 2 ? C.green : C.blue } });
    s.addShape(pres.shapes.OVAL, { x: 0.95, y: y + 0.32, w: 0.5, h: 0.5, fill: { color: i % 2 ? C.green : C.blue } });
    s.addText(String(i + 1), { x: 0.95, y: y + 0.32, w: 0.5, h: 0.5, fontFace: HEAD, fontSize: 20, bold: true, color: C.bg, align: "center", valign: "middle", margin: 0 });
    s.addText([
      { text: L[0] + "  ", options: { color: C.white, bold: true, fontSize: 17 } },
      { text: L[1], options: { color: i % 2 ? C.green : C.blue, fontFace: MONO, fontSize: 13 } },
    ], { x: 1.7, y: y + 0.13, w: 10.8, h: 0.42, fontFace: HEAD, align: "left", valign: "middle", margin: 0 });
    s.addText(L[2], { x: 1.7, y: y + 0.55, w: 10.8, h: 0.5, fontFace: SANS, fontSize: 13.5, color: C.muted, align: "left", valign: "top", margin: 0 });
    y += 1.32;
  });
}
// --- Slide 4: Maze base class ---
{
  const s = pres.addSlide(); bg(s, C.bg);
  title(s, null, "核心基类设计 : Maze");
  panelTitle(s, 0.6, 1.35, 6, "抽象接口定义");
  bodyText(s, 0.6, 1.78, 6, 0.5, "纯虚函数保证多态;各生成算法只需重写 generate()。", 13);
  codeBlock(s, [
    "class Maze {",
    "public:",
    "    virtual void generate(int size,",
    "        int coinCount, int trapCount) = 0;",
    "    virtual QString algorithmName() const = 0;",
    "",
    "    bool isConnected() const;",
    "    int  computePathLength() const;",
    "    QVector<QVector<CellType>> grid() const;",
    "protected:",
    "    int m_size;",
    "    QVector<QVector<CellType>> m_grid;",
    "    QPoint m_start, m_end;",
    "    QVector<Step> m_steps;  // 动画快照",
    "};",
  ], { x: 0.6, y: 2.28, w: 6, h: 4.7, fontSize: 12.5 });

  panelTitle(s, 6.95, 1.35, 5.8, "数据结构设计");
  bodyText(s, 6.95, 1.78, 5.8, 0.5, "网格用枚举矩阵存储;每步生成都记录整格快照供回放。", 13);
  codeBlock(s, [
    "enum CellType {",
    "    Wall=0, Path=1, Start=2,",
    "    End=3, Coin=4, Trap=5, Boss=6",
    "};",
    "",
    "struct Step {",
    "    int row, col;",
    "    QString description;",
    "    // 当前整张网格的拷贝",
    "    QVector<QVector<CellType>>",
    "        gridSnapshot;",
    "};",
  ], { x: 6.95, y: 2.28, w: 5.8, h: 4.0, fontSize: 12.5 });
}

// --- Slide 5: MazeManager singleton ---
{
  const s = pres.addSlide(); bg(s, C.bg);
  title(s, null, "MazeManager : 单例数据中枢");
  bodyText(s, 0.6, 1.35, 6, 1.5, [
    { text: "全局唯一实例", options: { color: C.white, bold: true, breakLine: true, fontSize: 14 } },
    { text: "它不跑算法、也不含 QTimer,而是承担「数据仓库 + 信号通知」职责:持有 4 个迷宫指针、DP 结果、Boss 配置与玩家 HP / 金币 / 坐标,数据变更时发射 Qt 信号驱动各页面刷新。", options: { color: C.muted, fontSize: 13.5 } },
  ], 13.5);
  codeBlock(s, [
    "class MazeManager : public QObject {",
    "    Q_OBJECT",
    "public:",
    "    static MazeManager* instance();",
    "    void  setMaze(int index, Maze *maze);",
    "    Maze* getMaze(int index);",
    "    Maze* getBestMaze();",
    "signals:",
    "    void mazeGenerated(int index);",
    "    void dpCompleted();",
    "    void bossCalculated();",
    "private:",
    "    Maze *m_mazeList[4];",
    "    static MazeManager *s_instance;",
    "};",
  ], { x: 0.6, y: 3.0, w: 6.0, h: 4.1, fontSize: 12.5 });

  // right: singleton call-out
  s.addShape(pres.shapes.ROUNDED_RECTANGLE, { x: 7.1, y: 1.5, w: 5.6, h: 5.4, fill: { color: C.card }, line: { color: C.line, width: 1 }, rectRadius: 0.08 });
  s.addText("职责一览", { x: 7.4, y: 1.75, w: 5, h: 0.5, fontFace: HEAD, fontSize: 17, bold: true, color: C.blue, align: "left", valign: "middle", margin: 0 });
  const items = [
    ["持有 4 套迷宫", "m_mazeList[4],支持多算法并排对比"],
    ["缓存计算结果", "DPResult / BossResult 跨页面复用"],
    ["维护玩家状态", "HP=50、金币、当前坐标"],
    ["信号驱动 UI", "mazeGenerated / dpCompleted 等"],
  ];
  let yy = 2.45;
  items.forEach((it, i) => {
    s.addShape(pres.shapes.OVAL, { x: 7.4, y: yy + 0.05, w: 0.22, h: 0.22, fill: { color: i % 2 ? C.green : C.blue } });
    s.addText(it[0], { x: 7.75, y: yy - 0.05, w: 4.7, h: 0.4, fontFace: HEAD, fontSize: 14.5, bold: true, color: C.white, align: "left", valign: "middle", margin: 0 });
    s.addText(it[1], { x: 7.75, y: yy + 0.33, w: 4.7, h: 0.5, fontFace: SANS, fontSize: 12, color: C.muted, align: "left", valign: "top", margin: 0 });
    yy += 1.08;
  });
}
// --- Slide 6: MazeGridWidget rendering ---
{
  const s = pres.addSlide(); bg(s, C.bg);
  title(s, null, "MazeGridWidget : QPainter 自绘渲染");
  bodyText(s, 0.6, 1.35, 6.0, 1.9, [
    { text: "为何不用堆叠控件?", options: { color: C.white, bold: true, breakLine: true, fontSize: 14 } },
    { text: "迷宫可达上百个格子,用 QWidget 拼装会卡顿。这里重写 paintEvent,用单个 QPainter 按 CellType 直接 fillRect 填充,并居中、等比缩放。", options: { color: C.muted, breakLine: true, fontSize: 13.5 } },
    { text: "\n四种绘制模式", options: { color: C.white, bold: true, breakLine: true, fontSize: 14 } },
    { text: "Normal 看生成过程与 DP 叠加层,Play 含战争迷雾,Thumbnail 用于对比缩略图。", options: { color: C.muted, fontSize: 13.5 } },
  ], 13.5);

  // color legend card (fills lower-left, doubles as visual element)
  const lx = 0.6, ly = 3.55, lw = 6.0;
  s.addShape(pres.shapes.ROUNDED_RECTANGLE, { x: lx, y: ly, w: lw, h: 3.1, fill: { color: C.card }, line: { color: C.line, width: 1 }, rectRadius: 0.06 });
  s.addText("drawCell:CellType → 填充色", { x: lx + 0.3, y: ly + 0.22, w: lw - 0.6, h: 0.45, fontFace: HEAD, fontSize: 15, bold: true, color: C.blue, align: "left", valign: "middle", margin: 0 });
  const legend = [
    ["Wall 墙", "8B7355"], ["Path 通路", "F5E6CA"],
    ["Start 起点", "00FF00"], ["End / Boss 终点", "FF0000"],
    ["Coin 金币", "FFD700"], ["Trap 陷阱", "8B00FF"],
  ];
  legend.forEach((g, i) => {
    const col = i % 2, row = Math.floor(i / 2);
    const ex = lx + 0.35 + col * 2.95, ey = ly + 0.85 + row * 0.72;
    s.addShape(pres.shapes.RECTANGLE, { x: ex, y: ey, w: 0.4, h: 0.4, fill: { color: g[1] }, line: { color: C.line, width: 1 } });
    s.addText(g[0], { x: ex + 0.55, y: ey - 0.03, w: 2.1, h: 0.46, fontFace: SANS, fontSize: 13, color: C.white, align: "left", valign: "middle", margin: 0 });
  });

  codeBlock(s, [
    "void MazeGridWidget::paintEvent(QPaintEvent*) {",
    "    QPainter painter(this);",
    "    int n = m_maze->size();",
    "    int side = qMin(width()/n, height()/n);",
    "    // 居中后按模式逐格填色",
    "    switch (m_drawMode) {",
    "    case ThumbnailMode: drawThumbnail(...); break;",
    "    case PlayMode:      drawPlay(...);      break;",
    "    default:            drawNormal(...);    break;",
    "    }",
    "}",
  ], { x: 6.95, y: 1.5, w: 5.8, fontSize: 12 });
}

// --- Slide 7: section 02 ---
sectionSlide("02.", "迷宫生成算法", "四种算法继承同一基类,可在对比页并排观察生成效果");
// --- Slide 8: four-algorithm overview ---
{
  const s = pres.addSlide(); bg(s, C.bg);
  title(s, null, "四种生成算法一览");
  const algos = [
    ["回溯法 (DFS)", "MazeBacktrack", "递归深搜 + 随机方向。主干道长、分支少。"],
    ["贪心 (MST)", "MazeGreedyMST", "随机化 Kruskal + 并查集。路径如蛛网、分支多。"],
    ["分治法", "MazeDivideConquer", "递归切墙留缺口。区域规整、走廊感强。"],
    ["分支限界 (BFS)", "MazeBranchBound", "随机生长树(类 Prim)。前沿队列扩展。"],
  ];
  const cw = 5.85, ch = 2.35, gx = 0.6, gy = 1.7, gap = 0.5;
  algos.forEach((a, i) => {
    const col = i % 2, row = Math.floor(i / 2);
    const x = gx + col * (cw + gap), y = gy + row * (ch + gap);
    s.addShape(pres.shapes.ROUNDED_RECTANGLE, { x, y, w: cw, h: ch, fill: { color: C.card }, line: { color: C.line, width: 1 }, rectRadius: 0.06 });
    s.addShape(pres.shapes.RECTANGLE, { x, y, w: cw, h: 0.09, fill: { color: i % 2 ? C.green : C.blue } });
    s.addText(a[0], { x: x + 0.35, y: y + 0.3, w: cw - 0.7, h: 0.5, fontFace: HEAD, fontSize: 20, bold: true, color: C.white, align: "left", valign: "middle", margin: 0 });
    s.addText(a[1], { x: x + 0.35, y: y + 0.85, w: cw - 0.7, h: 0.4, fontFace: MONO, fontSize: 14, color: i % 2 ? C.green : C.blue, align: "left", valign: "middle", margin: 0 });
    s.addText(a[2], { x: x + 0.35, y: y + 1.3, w: cw - 0.7, h: 0.85, fontFace: SANS, fontSize: 13.5, color: C.muted, align: "left", valign: "top", margin: 0, lineSpacingMultiple: 1.15 });
  });
}

// --- Slide 9: DFS backtrack ---
{
  const s = pres.addSlide(); bg(s, C.bg);
  title(s, null, "回溯法 (DFS) : 递归深搜生成");
  bodyText(s, 0.6, 1.35, 6.0, 2.3, [
    { text: "实现要点", options: { color: C.white, bold: true, breakLine: true, fontSize: 14 } },
    { text: "从 (1,1) 出发,每步随机打乱四个方向。格子按奇数坐标布点,相邻两格间隔 2,打通时把中间那道墙置为 Path。", options: { color: C.muted, breakLine: true, fontSize: 13.5 } },
    { text: "\n关键事实", options: { color: C.green, bold: true, breakLine: true, fontSize: 14 } },
    { text: "本项目直接用函数递归(系统调用栈)实现回溯,没有手动维护 std::stack;开墙也只是改枚举值,不涉及任何位运算掩码。", options: { color: C.muted, fontSize: 13.5 } },
  ], 13.5);
  codeBlock(s, [
    "void MazeBacktrack::dfs(int row, int col) {",
    "    m_grid[row][col] = Path;",
    "    addStep(row, col, \"DFS: visit\");",
    "    int dirs[4][2]  = {{-2,0},{2,0},{0,-2},{0,2}};",
    "    int walls[4][2] = {{-1,0},{1,0},{0,-1},{0,1}};",
    "    // 随机打乱方向顺序 order ...",
    "    for (int d : order) {",
    "        int nr = row + dirs[d][0];",
    "        int nc = col + dirs[d][1];",
    "        if (inBounds(nr,nc) && m_grid[nr][nc]==Wall){",
    "            m_grid[wr][wc] = Path;  // 打通中间墙",
    "            dfs(nr, nc);            // 系统递归回溯",
    "        }",
    "    }",
    "}",
  ], { x: 6.95, y: 1.5, w: 5.8, h: 4.65, fontSize: 11.5 });
}
// --- Slide 10: Kruskal MST ---
{
  const s = pres.addSlide(); bg(s, C.bg);
  title(s, null, "贪心 (MST) : 随机化 Kruskal + 并查集");
  bodyText(s, 0.6, 1.35, 6.0, 2.3, [
    { text: "图论建模", options: { color: C.white, bold: true, breakLine: true, fontSize: 14 } },
    { text: "每个奇坐标格是一个节点,格间的墙是边。把所有边收集后随机打乱,依次取出:若两端不连通则拆墙并合并集合。", options: { color: C.muted, breakLine: true, fontSize: 13.5 } },
    { text: "\n并查集实现", options: { color: C.green, bold: true, breakLine: true, fontSize: 14 } },
    { text: "项目里 find / unite 是写在 generateRandomizedKruskal() 内的 lambda(带路径压缩),并非独立的 DSU 类。", options: { color: C.muted, fontSize: 13.5 } },
  ], 13.5);
  codeBlock(s, [
    "QVector<int> parent(cellRows * cellCols);",
    "for (int i=0; i<parent.size(); ++i) parent[i]=i;",
    "",
    "auto find = [&](int x) -> int {   // 路径压缩",
    "    while (parent[x] != x) {",
    "        parent[x] = parent[parent[x]];",
    "        x = parent[x];",
    "    }",
    "    return x;",
    "};",
    "for (const Edge &e : edges) {     // 已随机打乱",
    "    if (find(id1) != find(id2)) {",
    "        unite(id1, id2);",
    "        m_grid[e.wr][e.wc] = Path; // 拆墙",
    "    }",
    "}",
  ], { x: 6.95, y: 1.5, w: 5.8, h: 4.65, fontSize: 11.5 });
}

// --- Slide 11: Divide & Conquer + Branch & Bound ---
{
  const s = pres.addSlide(); bg(s, C.bg);
  title(s, null, "分治法 与 分支限界 (BFS) 生成");
  panelTitle(s, 0.6, 1.35, 6, "分治法:递归切墙");
  bodyText(s, 0.6, 1.78, 6, 0.6, "满格通路开始,选偶数行/列建墙、在奇数位留一个缺口,再递归处理子区域。", 12.5);
  codeBlock(s, [
    "void MazeDivideConquer::divide(",
    "        int r1,int c1,int r2,int c2) {",
    "    // 偶数索引建墙,奇数索引留通道",
    "    for (int c=c1; c<=c2; ++c)",
    "        m_grid[wallRow][c] = Wall;",
    "    m_grid[wallRow][gapCol] = Path; // 缺口",
    "    divide(r1, c1, wallRow-1, c2);",
    "    divide(wallRow+1, c1, r2, c2);",
    "}",
  ], { x: 0.6, y: 2.5, w: 6.0, fontSize: 11.5 });

  panelTitle(s, 6.95, 1.35, 5.8, "分支限界:随机生长树");
  bodyText(s, 6.95, 1.78, 5.8, 0.6, "维护一个前沿(frontier)集合,每次随机取一个前沿格,向随机未访问邻居扩展,类 Prim。", 12.5);
  codeBlock(s, [
    "void MazeBranchBound::bfsGenerate(){",
    "  frontier.append(QPoint(1,1));",
    "  while (!frontier.isEmpty()) {",
    "    int idx = rand() % frontier.size();",
    "    // 取随机未访问邻居并打通",
    "    m_grid[wr][wc]   = Path;",
    "    m_grid[cell] = Path;",
    "    frontier.append(cell);",
    "  }",
    "}",
  ], { x: 6.95, y: 2.5, w: 5.8, h: 3.5, fontSize: 11.5 });
}

// --- Slide 12: section 03 ---
sectionSlide("03.", "资源规划与 Boss 战斗", "树形 DP 求最优收益路径 · 状态空间 BFS 求最少回合");
// --- Slide 13: DP resource path (real algorithm) ---
{
  const s = pres.addSlide(); bg(s, C.bg);
  title(s, null, "树形动态规划 : 迷宫最优收益路径");
  bodyText(s, 0.6, 1.35, 6.0, 2.6, [
    { text: "关键洞察 : 完美迷宫是一棵树", options: { color: C.green, bold: true, breakLine: true, fontSize: 14 } },
    { text: "四种生成算法都产出无环迷宫,任意两点路径唯一。故起点到终点有唯一「主干道」(必经),分叉出的「侧枝」可选、进去须原路返回。", options: { color: C.muted, breakLine: true, fontSize: 13.5 } },
    { text: "\n实现思路", options: { color: C.white, bold: true, breakLine: true, fontSize: 14 } },
    { text: "BFS 建树求深度与父节点、标记主干道;再按 BFS 逆序做一趟后序遍历(叶子→根),算每棵子树净收益 bestVal:主干道子节点必计入,侧枝仅当 bestVal>0 才进。", options: { color: C.muted, fontSize: 13.5 } },
  ], 13.5);
  codeBlock(s, [
    "// BFS 建树: depth[][], parent[][], bfsOrder",
    "// 回溯 parent 标记主干道 onMainPath[][]",
    "// 按 bfsOrder 逆序后序遍历(叶子→根)",
    "for (int i=bfsOrder.size()-1; i>=0; --i) {",
    "  auto [r,c] = bfsOrder[i];",
    "  bestVal[r][c] = cellVal(r,c); // Coin+ / Trap-",
    "  for (每个子节点 (nr,nc): depth 更大) {",
    "    if (onMainPath[nr][nc])       // 主干道必经",
    "      bestVal[r][c] += bestVal[nr][nc];",
    "    else if (bestVal[nr][nc] > 0) // 侧枝正收益才进",
    "      bestVal[r][c] += bestVal[nr][nc];",
    "} }",
    "result.maxValue = bestVal[start];",
  ], { x: 6.95, y: 1.5, w: 5.8, fontSize: 11.5 });
}

// --- Slide 14: DP path reconstruction ---
{
  const s = pres.addSlide(); bg(s, C.bg);
  title(s, null, "树形 DP : 结果提取与路径重构");
  panelTitle(s, 0.6, 1.35, 6, "最大收益");
  bodyText(s, 0.6, 1.78, 6, 0.6, "起点子树的 bestVal 即为从起点到终点可获得的最大净收益,连同整张 bestVal 表一起返回供渲染叠加。", 13);
  codeBlock(s, [
    "result.maxValue = bestVal[start];",
    "result.dpTable  = bestVal;",
  ], { x: 0.6, y: 2.5, w: 6.0, h: 1.5, fontSize: 12.5 });

  panelTitle(s, 6.95, 1.35, 5.8, "沿主干道行走 + 侧枝递归");
  bodyText(s, 6.95, 1.78, 5.8, 0.6, "从起点沿主干道走向终点,每到分叉点就递归进入正收益侧枝并原路返回,拼出最优路径供 MazeGridWidget 描金线。", 13);
  codeBlock(s, [
    "QPoint cur = start;",
    "while (true) {",
    "  path.append(cur);",
    "  if (cur == end) break;",
    "  // 在分叉点递归探索正收益侧枝并返回",
    "  for (每个侧枝子节点 nb: bestVal[nb]>0)",
    "    walkBranch(nb, ..., path);",
    "  cur = 主干道上的下一个子节点;",
    "}",
    "result.optimalPath = path;",
  ], { x: 6.95, y: 2.5, w: 5.8, h: 3.4, fontSize: 12 });
}

// --- Slide 15: Boss battle branch & bound ---
{
  const s = pres.addSlide(); bg(s, C.bg);
  title(s, null, "Boss 战斗 : 状态空间 BFS 求最少回合");
  bodyText(s, 0.6, 1.35, 6.0, 2.6, [
    { text: "多 Boss + 技能冷却", options: { color: C.green, bold: true, breakLine: true, fontSize: 14 } },
    { text: "玩家有多个带冷却的技能,需依次击败多个 Boss。把局面编码为状态 (第几个Boss, 剩余HP, 各技能冷却),在状态图上搜索。", options: { color: C.muted, breakLine: true, fontSize: 13.5 } },
    { text: "\n为何用 BFS + 下界剪枝", options: { color: C.white, bold: true, breakLine: true, fontSize: 14 } },
    { text: "每释放技能恰推进一回合,故回合数=状态图层数,普通 BFS 首达通关即最少回合。冷却用混合进制编码整数、状态去重;再用乐观下界 ⌈剩余HP/最大伤害⌉ 剪枝。", options: { color: C.muted, fontSize: 13.5 } },
  ], 13.5);
  codeBlock(s, [
    "// 状态 = (bi 第几个Boss, hp 剩余血, cd 冷却)",
    "// 冷却混合进制编码; 打包成一维 key",
    "dist[startKey] = 0; q.push(startKey);",
    "while (!q.empty()) {",
    "  int key = q.front(); q.pop();",
    "  auto [bi,hp,cd] = 解包(key);",
    "  // 乐观下界剪枝",
    "  if (r + ceil(remainHP/maxDmg) >= minRounds)",
    "      continue;",
    "  for (每个冷却就绪技能 si) {",
    "    nh = hp - dmg[si];  ncd = tick(cd,si);",
    "    if (nh<=0) { 换下一个Boss 或 通关; }",
    "    if (r+1 < dist[nkey]) q.push(nkey);",
    "} }",
  ], { x: 6.95, y: 1.5, w: 5.8, h: 4.65, fontSize: 11.5 });
}
// --- Slide 16: highlights & summary ---
{
  const s = pres.addSlide(); bg(s, C.bg);
  title(s, null, "项目亮点与总结");
  const cards = [
    ["多算法对比", "统一 Maze 基类下并排运行 DFS、Kruskal、分治、分支限界四种生成算法,直观对比结构差异。"],
    ["自绘高性能渲染", "跳过控件堆叠,重写 paintEvent 用 QPainter 按 CellType 直接填充网格,支持生成动画逐帧回放。"],
    ["完整算法闭环", "从迷宫生成,到树形 DP 求最优收益路径,再到状态空间 BFS 规划多 Boss 战斗,覆盖多类经典算法。"],
  ];
  const cw = 3.85, ch = 3.6, gx = 0.6, gy = 1.9, gap = 0.5;
  cards.forEach((cd, i) => {
    const x = gx + i * (cw + gap);
    s.addShape(pres.shapes.ROUNDED_RECTANGLE, { x, y: gy, w: cw, h: ch, fill: { color: C.card }, line: { color: C.line, width: 1 }, rectRadius: 0.06 });
    s.addShape(pres.shapes.OVAL, { x: x + cw / 2 - 0.45, y: gy + 0.45, w: 0.9, h: 0.9, fill: { color: i === 1 ? C.green : C.blue } });
    s.addText(String(i + 1), { x: x + cw / 2 - 0.45, y: gy + 0.45, w: 0.9, h: 0.9, fontFace: HEAD, fontSize: 32, bold: true, color: C.bg, align: "center", valign: "middle", margin: 0 });
    s.addText(cd[0], { x: x + 0.3, y: gy + 1.55, w: cw - 0.6, h: 0.55, fontFace: HEAD, fontSize: 19, bold: true, color: C.white, align: "center", valign: "middle", margin: 0 });
    s.addText(cd[1], { x: x + 0.35, y: gy + 2.15, w: cw - 0.7, h: 1.3, fontFace: SANS, fontSize: 13.5, color: C.muted, align: "center", valign: "top", margin: 0, lineSpacingMultiple: 1.2 });
  });
}

// --- Slide 17: closing ---
{
  const s = pres.addSlide(); bg(s, C.bg);
  s.addShape(pres.shapes.RECTANGLE, { x: 0, y: 0, w: W, h: 0.12, fill: { color: C.blue } });
  s.addShape(pres.shapes.RECTANGLE, { x: 0, y: H - 0.12, w: W, h: 0.12, fill: { color: C.green } });
  s.addText("Thank You", { x: 0.6, y: 2.6, w: 12.1, h: 1.2, fontFace: HEAD, fontSize: 54, bold: true, color: C.blue, align: "center", valign: "middle", margin: 0 });
  s.addText("欢迎探讨 Qt 框架实现细节与 C++ 数据结构、算法设计",
    { x: 0.6, y: 4.0, w: 12.1, h: 0.6, fontFace: SANS, fontSize: 19, color: C.muted, align: "center", valign: "middle", margin: 0 });
  s.addText("C++17  ·  Qt 6.11  ·  MinGW 64-bit",
    { x: 0.6, y: 4.75, w: 12.1, h: 0.5, fontFace: MONO, fontSize: 14, color: C.green, align: "center", valign: "middle", margin: 0 });
}

pres.writeFile({ fileName: "MazeGame_源码深度解析_修订版.pptx" })
  .then(f => console.log("WROTE: " + f))
  .catch(e => { console.error(e); process.exit(1); });
