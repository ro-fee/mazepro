// ============================================================================
// 文件：maze_branch_bound.cpp
// 作用：实现"分支限界(BFS)"迷宫生成算法，本质是【随机化生长树 / Prim 风格】方法。
//
// 【算法核心思想】
//   维护一个"前沿(frontier)"集合，里面装着"已经并入迷宫、但可能还有未访问邻居"的单元格：
//     1. 从起点 (1,1) 出发，把它并入迷宫并放进前沿。
//     2. 每一轮从前沿中【随机】挑一个单元格 cur（不是取队首，所以不是严格 BFS）。
//     3. 找出 cur 所有"还是墙(未访问)"的邻居；若一个都没有，就把 cur 移出前沿。
//     4. 若有，则随机挑一个未访问邻居，打通两者之间的墙，把新单元格并入迷宫并加进前沿。
//     5. 再检查 cur 是否还有未访问邻居，没有就把它移出前沿。
//   重复到前沿为空，所有单元格都并入迷宫为止。
//
// 【为什么是"生长树 / Prim 风格"而非普通 BFS】
//   由于每轮是从前沿里"随机"选格子扩展（而不是先进先出），生长方式介于 Prim 与随机之间，
//   得到的迷宫分叉较均匀、走廊不会过长。若改成永远取最新加入的格子就退化成 DFS，
//   取最旧的则接近 BFS——随机选取是二者的折中。
//
// 【奇偶坐标与"跳 2 格"】同其它生成器：单元格在奇数坐标，墙在偶数坐标，
//   邻居在"跳 2 格"处，两单元格中间墙的坐标 = 两者坐标的平均值 (a+b)/2。
//
// 【结果性质】每个新单元格只在被打通时并入一次，不会重复 => 无环；最终覆盖全部可达单元格
//   => 连通。因此仍是一棵生成树(完美迷宫)。
// 【复杂度】每个单元格进出前沿常数次、邻居检查常数次，时间约 O(V)=O(n²)；
//   前沿最多容纳 O(V) 个格子，空间 O(V)。
// ============================================================================

#include "maze_branch_bound.h"
#include <QQueue>             // （历史遗留头文件，本实现用 QVector 当前沿，未真正用队列）
#include <QRandomGenerator>   // 随机选前沿格子、随机选邻居、随机方向顺序
#include <algorithm>          // 提供 std::swap（打乱方向顺序）

// 构造函数：无需额外初始化
MazeBranchBound::MazeBranchBound() {}

// 迷宫生成入口函数（重写基类 Maze::generate）
void MazeBranchBound::generate(int size, int coinCount, int trapCount)
{
    // 确保迷宫尺寸为奇数（奇=单元格、偶=墙 的坐标约定）
    int n = (size % 2 == 0) ? size + 1 : size;
    m_size = n;          // 保存边长
    clearSteps();        // 清空生成步骤（动画回放用）
    m_coins.clear();     // 清空旧金币
    m_traps.clear();     // 清空旧陷阱

    // 初始填充墙壁
    // 与雕刻类算法一致：先全是墙，再由生长树逐格打通。
    m_grid.resize(n);
    for (int r = 0; r < n; ++r) {
        m_grid[r].resize(n);
        for (int c = 0; c < n; ++c)
            m_grid[r][c] = Wall;
    }

    // 使用BFS变体（随机化生长树算法）生成迷宫（核心步骤）
    bfsGenerate();

    // 设置起点和终点
    m_start = QPoint(1, 0);
    m_end = QPoint(n - 2, n - 1);
    m_grid[1][0] = Start;
    m_grid[n - 2][n - 1] = End;

    // 确保终点可达：终点左侧若仍是墙，则开一个口，避免终点被封死
    if (m_end.y() - 1 >= 0 && m_grid[m_end.x()][m_end.y() - 1] == Wall)
        m_grid[m_end.x()][m_end.y() - 1] = Path;

    // 随机放置金币和陷阱（基类实现）
    placeCoinsAndTraps(coinCount, trapCount);
}

// 随机化生长树的具体实现（迷宫生成主体）
void MazeBranchBound::bfsGenerate()
{
    // 随机化生长树算法（类似Prim算法但使用队列）
    // 从(1,1)开始，维护一个"前沿"集合，随机选择前沿格子进行扩展
    // 这里用 QVector 充当前沿容器（并非真正的队列，因为下面是随机取而非按序取）。
    QVector<QPoint> frontier;
    frontier.append(QPoint(1, 1));      // 起始单元格 (1,1) 入前沿
    m_grid[1][1] = Path;                // 把起点并入迷宫（改为通路）
    addStep(1, 1, "BFS: 开始于 (1,1)"); // 记录起始步骤

    while (!frontier.isEmpty()) {       // 前沿非空就持续扩展
        // 随机选择一个前沿格子（而非总是选最少选择的）
        // 这样生成的迷宫更有趣，不会偏向某种模式
        // bounded(size) 返回 [0, size-1]，即随机下标；这一步是"生长树"随机性的关键。
        int idx = QRandomGenerator::global()->bounded(frontier.size());
        QPoint cur = frontier[idx];

        // 获取当前格子的邻居（跳跃两个格子的单元格）
        // getNeighbors 返回的是"跳 2 格"的相邻单元格坐标（已随机过顺序、已做边界过滤）。
        auto neighbors = getNeighbors(cur.x(), cur.y());
        QVector<QPoint> unvisited;
        for (auto &nb : neighbors) {
            if (m_grid[nb.x()][nb.y()] == Wall)   // 仍是墙 => 该邻居尚未并入迷宫
                unvisited.append(nb);
        }

        // 如果当前格子没有未访问的邻居，从前沿中移除
        // 说明 cur 四周都已并入迷宫，它已无扩展价值，出前沿；continue 进入下一轮。
        if (unvisited.isEmpty()) {
            frontier.removeAt(idx);
            continue;
        }

        // 随机选择一个未访问的邻居
        int pick = QRandomGenerator::global()->bounded(unvisited.size());
        QPoint cell = unvisited[pick];

        // 打通当前格子和目标格子之间的墙壁
        // 两个单元格相距 2，中间墙的坐标就是它们坐标的中点(平均值)。
        int wr = (cur.x() + cell.x()) / 2;   // 中间墙行 = 两格行坐标的平均
        int wc = (cur.y() + cell.y()) / 2;   // 中间墙列 = 两格列坐标的平均
        m_grid[wr][wc] = Path;               // 打通中间那堵墙
        m_grid[cell.x()][cell.y()] = Path;   // 把新单元格并入迷宫（标记通路=已访问）
        addStep(cell.x(), cell.y(),
                QString("BFS: 打通格子 (%1,%2)").arg(cell.x()).arg(cell.y()));

        // 将新访问的格子加入前沿（它可能还带着自己的未访问邻居，供后续继续生长）
        frontier.append(cell);

        // 如果当前格子没有更多未访问邻居，从前沿中移除
        // 刚才已消耗掉 cur 的一个未访问邻居，这里重新扫描一遍看是否还剩；
        // 没有剩余就把 cur 移出前沿。注意：本轮只从 cur 扩展了 1 个邻居，
        // 若 cur 还有别的未访问邻居，则它留在前沿，等以后被再次随机选中。
        bool hasMore = false;
        for (auto &nb : getNeighbors(cur.x(), cur.y())) {
            if (m_grid[nb.x()][nb.y()] == Wall) { hasMore = true; break; }
        }
        if (!hasMore)
            frontier.removeAt(idx);
    }
}

// 获取 (row,col) 的相邻单元格坐标（跳 2 格），并已随机化返回顺序、过滤越界。
QVector<QPoint> MazeBranchBound::getNeighbors(int row, int col) const
{
    // 获取当前格子的所有潜在邻居（跳跃两格）
    // 返回的坐标是单元格位置，而非墙壁位置
    QVector<QPoint> result;
    int dirs[4][2] = {{-2,0},{2,0},{0,-2},{0,2}};   // 四个方向：上、下、左、右，各跳 2 格

    // 随机化方向顺序以增加迷宫多样性
    // 同样是 Fisher-Yates 洗牌，打乱 order 后再按其顺序取方向 => 邻居返回顺序随机。
    QVector<int> order = {0, 1, 2, 3};
    for (int i = 3; i > 0; --i) {
        int j = QRandomGenerator::global()->bounded(i + 1);
        std::swap(order[i], order[j]);
    }

    for (int d : order) {
        int nr = row + dirs[d][0];   // 邻居行（跳 2 格）
        int nc = col + dirs[d][1];   // 邻居列（跳 2 格）
        // 只保留落在迷宫"内部"（不含最外圈边界）的邻居，严格不等号排除第 0 与第 m_size-1 行/列。
        if (nr > 0 && nr < m_size - 1 && nc > 0 && nc < m_size - 1)
            result.append(QPoint(nr, nc));
    }
    return result;
}
