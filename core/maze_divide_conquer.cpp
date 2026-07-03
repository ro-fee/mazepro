// ============================================================================
// 文件：maze_divide_conquer.cpp
// 作用：实现"分治法(递归分割)"迷宫生成算法。
//
// 【算法核心思想】
//   分治法与前几种"雕刻通路"的思路相反：它从一个"内部全是空地(通路)"的房间开始，
//   通过不断地"建墙 + 留一个门"来把大空间切成越来越小的子空间：
//     1. 面对一个矩形区域，选择建一道"水平墙"或"垂直墙"把它一分为二。
//     2. 在这道墙上随机留一个"通道(门)"，保证被分开的两半仍然连通。
//     3. 对分出的两个子矩形分别递归重复上述过程。
//     4. 当区域小到无法再放墙时(高或宽 < 3)停止递归。
//
// 【奇偶坐标的关键约定】
//   单元格(房间格)位于奇数行/列，墙位于偶数行/列。因此：
//     - 建墙时墙必须落在"偶数"坐标(如 r1+1, r1+3, ...)，否则会把房间劈成两半；
//     - 留门时门必须落在"奇数"坐标(房间列/行)，这样门正对着一个房间，
//       不会被后续在垂直/水平方向上建的墙重新堵死。
//   代码里用 "起点 + 偶数偏移*2" 保证墙落在偶数格，用 "起点 + 奇数偏移*2" 保证门落在奇数格。
//
// 【分割方向的选择策略】
//   为避免生成又细又长的走廊，算法倾向于"在较长的一边建墙"把长边切短：
//   若高度远大于宽度(h > w*2)就建水平墙，若宽度远大于高度(w > h*2)就建垂直墙，
//   两者接近时随机选一个方向。
//
// 【结果性质】
//   每次分割都恰好留一个门，因此两个子区域之间有且仅有一条连接；层层递归下来，
//   整张迷宫仍是"连通且无环"的树(完美迷宫)。视觉上呈现明显的"矩形嵌套/长直墙"风格。
//
// 【复杂度】
//   每个格子最多被写一次墙，递归划分类似线段树，时间约 O(n²)，递归深度 O(log(边长)) 量级。
// ============================================================================

#include "maze_divide_conquer.h"
#include <QRandomGenerator>   // 用于随机决定墙的位置、门的位置以及分割方向

// 构造函数：无需额外初始化，成员由基类 Maze 管理
MazeDivideConquer::MazeDivideConquer() {}

// 迷宫生成入口函数（重写基类 Maze::generate）
//   size / coinCount / trapCount 含义同其它生成器。
void MazeDivideConquer::generate(int size, int coinCount, int trapCount)
{
    // 确保迷宫尺寸为奇数（保证奇数=房间、偶数=墙 的坐标约定成立）
    int n = (size % 2 == 0) ? size + 1 : size;
    m_size = n;          // 保存边长
    clearSteps();        // 清空生成步骤记录（用于动画回放）
    m_coins.clear();     // 清空旧金币
    m_traps.clear();     // 清空旧陷阱

    // 初始化：边界为墙壁，内部为路径
    // 与"雕刻类"算法相反，分治法初始时内部是一整片空地(Path)，四周包一圈墙(Wall)。
    m_grid.resize(n);
    for (int r = 0; r < n; ++r) {
        m_grid[r].resize(n);
        for (int c = 0; c < n; ++c) {
            if (r == 0 || r == n - 1 || c == 0 || c == n - 1)
                m_grid[r][c] = Wall;   // 四周边界：第 0/n-1 行、第 0/n-1 列全为墙
            else
                m_grid[r][c] = Path;   // 内部初始为通路（之后由 divide 逐步加墙分隔）
        }
    }

    // 设置起点和终点
    m_start = QPoint(1, 0);            // 起点在左边界开口处
    m_end = QPoint(n - 2, n - 1);      // 终点在右边界开口处
    m_grid[1][0] = Start;
    m_grid[n - 2][n - 1] = End;

    // 在内部区域递归划分：从(1,1)到(n-2, n-2)
    // 墙壁建在偶数位置，通道留在奇数位置
    // 传入的四个参数界定了要分割的矩形范围：左上角(1,1)到右下角(n-2,n-2)，即整个内部区域。
    divide(1, 1, n - 2, n - 2);

    // 随机放置金币和陷阱（基类实现）
    placeCoinsAndTraps(coinCount, trapCount);
}

// 递归分割函数：对矩形区域 [r1,c1]（左上）到 [r2,c2]（右下）建一道墙并留一个门。
// 约定：r1、c1 为奇数（房间坐标），r2、c2 为奇数，区域两端都是房间行/列。
void MazeDivideConquer::divide(int r1, int c1, int r2, int c2)
{
    // 分治法的核心递归函数
    // 在当前矩形区域[r1,c1]到[r2,c2]中随机建一道墙，留一个通道
    int h = r2 - r1 + 1;  // 当前区域高度（行数）
    int w = c2 - c1 + 1;  // 当前区域宽度（列数）

    // 区域太小则停止递归
    // 要建一道墙至少需要 3 格：房间-墙-房间。若某方向不足 3 格，则该方向无法再分。
    bool canHorizontal = (h >= 3);  // 高度足够建水平墙（把区域切成上下两半）
    bool canVertical = (w >= 3);    // 宽度足够建垂直墙（把区域切成左右两半）

    if (!canHorizontal && !canVertical) return;   // 高、宽都不足 3，区域已是最小单元，递归终止

    // 决定建水平墙还是垂直墙
    // 策略：优先在较长的方向上建墙，避免产生过于狭长的区域
    bool horizontal;
    if (!canHorizontal)
        horizontal = false;         // 高度不够，只能建垂直墙
    else if (!canVertical)
        horizontal = true;          // 宽度不够，只能建水平墙
    else if (h > w * 2)
        horizontal = true;          // 高度远大于宽度(超过两倍)，建水平墙把"高"切短
    else if (w > h * 2)
        horizontal = false;         // 宽度远大于高度(超过两倍)，建垂直墙把"宽"切短
    else
        horizontal = QRandomGenerator::global()->bounded(2) == 0;  // 形状接近正方形时随机决定(bounded(2)得 0 或 1)

    if (horizontal) {
        // ---- 建水平墙 ----
        // 墙必须建在偶数行（奇数行是单元格行）
        // r1是奇数，r2是奇数，偶数行：r1+1, r1+3, ..., r2-1
        // numWalls 是这些候选偶数行的个数。例如 h=5 时偶数行有 r1+1、r1+3 两个，(5-1)/2=2。
        int numWalls = (h - 1) / 2;  // 可选的墙位置数量
        // 从候选偶数行里随机挑一行：r1+1 是第一条候选墙，再加"随机个数 * 2"跳到其它偶数行。
        // bounded(numWalls) 取 [0, numWalls-1]，乘 2 保证仍落在偶数行上。
        int wallRow = r1 + 1 + QRandomGenerator::global()->bounded(numWalls) * 2;

        // 通道必须开在奇数列（单元格列，不能被垂直墙阻断）
        // 门开在房间列(奇数列)才能正对房间；c1 是奇数，加"随机个数 * 2"仍是奇数。
        // numCells 是该行内房间列的个数：w 列中奇数列有 (w+1)/2 个。
        int numCells = (w + 1) / 2;
        int gapCol = c1 + QRandomGenerator::global()->bounded(numCells) * 2;

        // 建墙（全部填满）
        // 先把选中的这一行从 c1 到 c2 全部填成墙，形成一道完整的横墙。
        for (int c = c1; c <= c2; ++c)
            m_grid[wallRow][c] = Wall;
        // 开一个通道
        // 再在墙上抠出一个门（改回 Path），使墙上下两侧保持连通。
        m_grid[wallRow][gapCol] = Path;

        // 记录本步：墙所在行 + 门坐标（arg 依次填充 %1,%2,%3）
        addStep(wallRow, gapCol,
                QString("分治法:水平墙行%1,通道(%2,%3)").arg(wallRow).arg(wallRow).arg(gapCol));

        // 递归划分为上下两个子区域（墙那一行本身不再参与，故用 wallRow-1 / wallRow+1）
        divide(r1, c1, wallRow - 1, c2);  // 上半部分：墙上方的矩形
        divide(wallRow + 1, c1, r2, c2);  // 下半部分：墙下方的矩形
    } else {
        // ---- 建垂直墙 ----
        // 墙必须建在偶数列（与水平墙对称：偶数列是墙列）
        int numWalls = (w - 1) / 2;   // 候选偶数列的个数
        // 随机挑一列：c1+1 为第一条候选墙列，加"随机个数 * 2"跳到其它偶数列。
        int wallCol = c1 + 1 + QRandomGenerator::global()->bounded(numWalls) * 2;

        // 通道开在奇数行（房间行），保证门正对房间、不被水平墙堵死
        int numCells = (h + 1) / 2;   // 该列内房间行的个数
        int gapRow = r1 + QRandomGenerator::global()->bounded(numCells) * 2;

        // 建墙
        // 把选中的这一列从 r1 到 r2 全部填成墙，形成一道完整的竖墙。
        for (int r = r1; r <= r2; ++r)
            m_grid[r][wallCol] = Wall;
        // 开通道
        // 在竖墙上抠出一个门，使墙左右两侧保持连通。
        m_grid[gapRow][wallCol] = Path;

        addStep(gapRow, wallCol,
                QString("分治法:垂直墙列%1,通道(%2,%3)").arg(wallCol).arg(gapRow).arg(wallCol));

        // 递归划分为左右两个子区域（墙那一列本身不再参与）
        divide(r1, c1, r2, wallCol - 1);  // 左半部分：墙左侧的矩形
        divide(r1, wallCol + 1, r2, c2);  // 右半部分：墙右侧的矩形
    }
}

// 预留的合法性检查接口：当前实现始终返回 true（参数名省略表示未使用）。
// 保留它是为了将来扩展"是否值得继续分割"的判断逻辑，目前分割的终止条件已在 divide 内处理。
bool MazeDivideConquer::isValidDivide(int, int, int, int) { return true; }
