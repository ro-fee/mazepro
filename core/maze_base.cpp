// ============================================================================
// 文件：maze_base.cpp
// 作用：实现 maze_base.h 中声明的 Maze 基类的各个成员函数。
//       这里集中了迷宫的“通用算法”部分（与具体如何生成迷宫无关）：
//         - 网格基本操作（设置格子、记录生成步骤）
//         - 图论检测（连通性 isConnected、树结构判定 hasUniquePath）
//         - 最短路径（computePathLength、getPath，均基于 BFS 广度优先搜索）
//         - 分支复杂度统计（countBranches）
//         - 金币/陷阱的随机布置（placeCoinsAndTraps）
//         - 序列化/反序列化（toString / fromString）
// ============================================================================
#include "maze_base.h"
#include <QQueue>            // QQueue<T>：队列容器，BFS（广度优先搜索）必备的“先进先出”结构
#include <QSet>              // QSet<T>：哈希集合，用于 O(1) 判断某坐标是否在集合中
#include <QtMath>            // 提供 qRound 等数学工具函数
#include <QRandomGenerator>  // Qt 的随机数生成器，用于洗牌（随机打乱）金币/陷阱位置
#include <algorithm>         // 提供 std::swap（交换两个元素），洗牌时用到

// 构造函数：使用初始化列表把 m_size 设为 0，表示“当前是一个空迷宫，尚未生成”。
Maze::Maze() : m_size(0) {}
// 析构函数：基类没有需要手动释放的资源，因此函数体为空；
//           但它被声明为 virtual（见头文件），保证多态删除时行为正确。
Maze::~Maze() {}

// 设置某个格子的类型。
void Maze::setCell(int row, int col, CellType type)
{
    // 先做边界检查：只有当 (row,col) 落在合法范围 [0, m_size) 内才写入，
    // 防止数组越界访问导致程序崩溃。越界时本函数什么也不做（静默忽略）。
    if (row >= 0 && row < m_size && col >= 0 && col < m_size)
        m_grid[row][col] = type;  // 把目标格子改成指定类型
}

// 记录一步“生成动作”，供之后回放动画使用。
void Maze::addStep(int row, int col, const QString &desc)
{
    Step s;                    // 新建一条步骤记录
    s.row = row;               // 记录本步操作的行
    s.col = col;               // 记录本步操作的列
    s.description = desc;      // 记录文字描述
    s.gridSnapshot = m_grid;  // 保存当前迷宫快照用于回放
                              // （QVector 赋值是深拷贝，这里把整张网格完整复制一份存进步骤里）
    m_steps.append(s);         // 把这一步追加到步骤列表末尾
}

// 清空所有已记录的生成步骤（例如重新生成迷宫前调用）。
void Maze::clearSteps()
{
    m_steps.clear();  // 移除列表中的全部元素，长度归零
}

// 在已经生成好的迷宫上，随机布置 coinCount 个金币和 trapCount 个陷阱。
// 核心思路：把可放置的格子分成“必经之路上的”和“分支/岔路上的”两类，
//           然后按一定比例规则把金币、陷阱分配到这两类格子上，
//           使得玩家在主路和岔路上都能遇到奖励与风险，增强游戏性。
void Maze::placeCoinsAndTraps(int coinCount, int trapCount)
{
    // 获取唯一路径，排除终点前一格（BOSS位置）
    QVector<QPoint> onPath = getPath();  // getPath() 返回从起点到终点最短路径上的格子（不含起点/终点）
    // bossCell 定义为终点“左边一格”（同一行、列号减 1），这里是 BOSS 所在格，需要空出来。
    QPoint bossCell(m_end.x(), m_end.y() - 1);
    QSet<QPoint> pathSet;  // 用集合保存“主路格子”，方便后面 O(1) 快速查询某格是否在主路上
    for (auto &p : onPath) {
        if (p != bossCell)      // 主路中若恰好包含 BOSS 格，则把它排除，不当作可放置的主路格
            pathSet.insert(p);
    }

    // 分为必经路径格子和分支路径格子
    // 遍历整张网格，把所有“可通行的普通路径格”按“是否在主路上”分成两个列表。
    QVector<QPoint> onPathCells, offPathCells;  // onPathCells=主路格；offPathCells=岔路/分支格
    for (int r = 0; r < m_size; ++r) {
        for (int c = 0; c < m_size; ++c) {
            if (m_grid[r][c] != Path) continue;  // 只考虑普通 Path 格，跳过墙、起点、终点等
            QPoint pt(r, c);
            if (pt == bossCell) continue;  // BOSS位置不放金币陷阱
            if (pathSet.contains(pt))
                onPathCells.append(pt);     // 在主路集合里 → 归为“必经之路”
            else
                offPathCells.append(pt);    // 否则 → 归为“分支/岔路”
        }
    }

    // 定义一个洗牌（随机打乱）小工具（lambda 表达式）。
    // 采用经典的 Fisher–Yates 算法：从后往前，每次把当前元素与它之前（含自身）的随机位置交换，
    // 结果是得到一个均匀随机的排列，这样后续“取前若干个”就相当于随机抽取。
    auto shuffle = [](QVector<QPoint> &v) {
        for (int i = v.size() - 1; i > 0; --i)
            // bounded(i+1) 生成 [0, i] 范围内的随机下标，与位置 i 交换
            std::swap(v[i], v[QRandomGenerator::global()->bounded(i + 1)]);
    };
    shuffle(onPathCells);   // 打乱主路格顺序
    shuffle(offPathCells);  // 打乱岔路格顺序

    // === 金币 ===
    // 目标规则（注释原文）：金币至少一半放在必经之路上，放在分支上的比例大约“四分之一到二分之一”。
    // 先算出“放在分支上的金币数量 offC”：
    //   (coinCount + 3) / 4 是对 coinCount/4 的向上取整（约占 1/4）；
    //   coinCount / 3 约占 1/3；两者取较大值 qMax(...)，保证分支上不至于太少；
    //   再与 coinCount / 2（一半）取较小值 qMin(...)，保证分支上不超过一半。
    // 综合效果：offC 落在大约 [1/4, 1/2] 之间，从而主路上至少占一半。
    int offC = qMin(coinCount / 2, qMax((coinCount + 3) / 4, coinCount / 3));
    if (offC > offPathCells.size()) offC = offPathCells.size();  // 分支格子不够多时，能放多少放多少
    int onC = coinCount - offC;   // 剩下的金币放到主路上
    if (onC > onPathCells.size()) {
        // 若主路格子不足以放下 onC 个金币，则把主路填满，
        // 并尝试把溢出的金币改放到分支上（再次受分支容量限制）。
        onC = onPathCells.size();
        offC = coinCount - onC;
        if (offC > offPathCells.size()) offC = offPathCells.size();
    }

    // 真正放置主路上的金币：取洗牌后主路列表的前 onC 个格子。
    for (int i = 0; i < onC; ++i) {
        QPoint p = onPathCells[i];
        m_grid[p.x()][p.y()] = Coin;  // 把格子类型改为金币
        m_coins.append(p);             // 记录金币坐标，供后续查询/绘制
    }
    // 放置分支上的金币：取洗牌后分支列表的前 offC 个格子。
    for (int i = 0; i < offC; ++i) {
        QPoint p = offPathCells[i];
        m_grid[p.x()][p.y()] = Coin;
        m_coins.append(p);
    }

    // 计算“放完金币后各自剩下的格子”，供接下来放置陷阱使用（避免金币和陷阱重叠）。
    // mid(onC) 返回从下标 onC 开始到末尾的子列表，即“没被金币占用的主路格”。
    QVector<QPoint> onPathRemain = onPathCells.mid(onC);
    QVector<QPoint> offPathRemain = offPathCells.mid(offC);

    // === 陷阱 ===
    // 目标规则（注释原文）：陷阱最多一半放在必经之路上，分支上大约“四分之一到二分之一”。
    // onT：放到主路剩余格子上的陷阱数，最多为陷阱总数的一半，且不超过主路剩余格子数。
    int onT = qMin(trapCount / 2, onPathRemain.size());
    // offT：先按“剩余陷阱数(trapCount-onT)”与“陷阱一半、分支剩余格数”三者取最小，作为初值。
    int offT = qMin(trapCount - onT, qMin(trapCount / 2, offPathRemain.size()));
    // 若分支上分到的陷阱偏少（低于总数的约 1/4），且分支还有足够空位，
    // 则把分支陷阱数抬升到约 1/4（(trapCount+3)/4 是向上取整），保证岔路也有一定风险。
    if (offT < (trapCount + 3) / 4 && offPathRemain.size() >= (trapCount + 3) / 4)
        offT = qMin((trapCount + 3) / 4, offPathRemain.size());
    // 兜底：如果上一步的抬升导致主路+分支陷阱总数超过了目标 trapCount，
    // 则削减分支陷阱数，保证总数不超标。
    if (onT + offT > trapCount) offT = trapCount - onT;

    // 放置主路上的陷阱：从“主路剩余格子”里取前 onT 个。
    for (int i = 0; i < onT; ++i) {
        QPoint p = onPathRemain[i];
        m_grid[p.x()][p.y()] = Trap;  // 把格子类型改为陷阱
        m_traps.append(p);             // 记录陷阱坐标
    }
    // 放置分支上的陷阱：从“分支剩余格子”里取前 offT 个。
    for (int i = 0; i < offT; ++i) {
        QPoint p = offPathRemain[i];
        m_grid[p.x()][p.y()] = Trap;
        m_traps.append(p);
    }
}

void Maze::bfsMark(const QVector<QVector<CellType>> &grid,
                    QVector<QVector<bool>> &visited,
                    int startRow, int startCol) const
{
    // 广度优先搜索标记：从起点出发标记所有可达的非墙壁格子
    // 这是一个通用的“洪水填充”，把从 (startRow,startCol) 能走到的所有格子在 visited 中标为 true。
    // dirs 表示上、下、左、右四个方向的行列偏移量（BFS 只走四连通，不走斜对角）。
    int dirs[4][2] = {{-1,0},{1,0},{0,-1},{0,1}};
    QQueue<QPoint> q;                            // BFS 队列：保存“待扩展”的格子
    q.enqueue(QPoint(startRow, startCol));       // 起点入队
    visited[startRow][startCol] = true;          // 起点标记为已访问（防止重复入队）

    while (!q.isEmpty()) {                        // 队列非空就继续处理
        QPoint cur = q.dequeue();                // 取出队首格子
        for (int d = 0; d < 4; ++d) {            // 尝试它的四个方向邻居
            int nr = cur.x() + dirs[d][0];       // 邻居行 = 当前行 + 行偏移
            int nc = cur.y() + dirs[d][1];       // 邻居列 = 当前列 + 列偏移
            // 邻居必须：在网格内、尚未访问过、且不是墙，才可以走。
            if (nr >= 0 && nr < m_size && nc >= 0 && nc < m_size
                && !visited[nr][nc] && grid[nr][nc] != Wall) {
                visited[nr][nc] = true;          // 标记为已访问
                q.enqueue(QPoint(nr, nc));       // 入队，等待后续扩展
            }
        }
    }
}

bool Maze::isConnected() const
{
    // 检查迷宫连通性：从起点BFS，检查能否到达终点
    if (m_size == 0) return false;  // 空迷宫（未生成）直接判定为不连通
    // 创建一个 m_size × m_size 的访问标记矩阵，初值全部为 false（未访问）。
    QVector<QVector<bool>> visited(m_size,
        QVector<bool>(m_size, false));
    // 从起点做一次 BFS 洪水填充，把所有能到达的格子在 visited 里标为 true。
    bfsMark(m_grid, visited, m_start.x(), m_start.y());
    // 如果终点被标记过，说明起点能走到终点，即迷宫连通。
    return visited[m_end.x()][m_end.y()];
}

bool Maze::hasUniquePath() const
{
    // 判断迷宫是否是一棵树（完美迷宫）
    // 树的性质：对于连通无向图，边数 = 节点数 - 1
    // “完美迷宫”指任意两点之间都只有唯一通路、没有环。把可通行格看成图的节点、
    // 相邻可通行格之间看成一条边，则完美迷宫恰好构成一棵树。
    // 统计所有非墙壁节点和它们之间的边数
    int nodes = 0, edges = 0;  // nodes=节点数（非墙格数）；edges=边的计数（先按有向计，最后再除以2）
    int dirs[4][2] = {{-1,0},{1,0},{0,-1},{0,1}};  // 四方向偏移
    for (int r = 0; r < m_size; ++r) {
        for (int c = 0; c < m_size; ++c) {
            if (m_grid[r][c] == Wall) continue;  // 墙不算节点，跳过
            ++nodes;                              // 找到一个可通行格 → 节点数 +1
            for (int d = 0; d < 4; ++d) {         // 检查四个方向
                int nr = r + dirs[d][0];
                int nc = c + dirs[d][1];
                // 邻居在界内且不是墙 → 说明当前格与邻居之间存在一条边
                if (nr >= 0 && nr < m_size && nc >= 0 && nc < m_size
                    && m_grid[nr][nc] != Wall)
                    ++edges;                      // 边计数 +1（此处每条边会在两端各数一次）
            }
        }
    }
    edges /= 2;  // 每条边被计数两次，除以2得到实际边数
    return edges == nodes - 1;  // 树的判定条件（满足则认为是唯一通路的完美迷宫）
                                // 注意：本判定隐含假设图是连通的；边数=节点数-1 且连通才严格等价于树。
}

int Maze::computePathLength() const
{
    // BFS计算起点到终点的最短路径长度
    // 由于每一步代价都是 1，BFS 第一次到达某格时的距离就是最短距离。
    // dist[r][c] 记录从起点到 (r,c) 的最短步数；初值 -1 表示“尚未到达”。
    QVector<QVector<int>> dist(m_size, QVector<int>(m_size, -1));
    QQueue<QPoint> q;
    int dirs[4][2] = {{-1,0},{1,0},{0,-1},{0,1}};
    dist[m_start.x()][m_start.y()] = 0;  // 起点到自己的距离为 0
    q.enqueue(m_start);                   // 起点入队

    while (!q.isEmpty()) {
        QPoint cur = q.dequeue();          // 取队首
        if (cur == m_end)                  // 一旦弹出的是终点，此时的 dist 即为最短路径长度
            return dist[cur.x()][cur.y()];
        for (int d = 0; d < 4; ++d) {      // 扩展四个方向
            int nr = cur.x() + dirs[d][0];
            int nc = cur.y() + dirs[d][1];
            // 邻居在界内、还没被访问过（dist 仍为 -1）、且不是墙 → 可以走
            if (nr >= 0 && nr < m_size && nc >= 0 && nc < m_size
                && dist[nr][nc] == -1 && m_grid[nr][nc] != Wall) {
                dist[nr][nc] = dist[cur.x()][cur.y()] + 1;  // 邻居距离 = 当前距离 + 1
                q.enqueue(QPoint(nr, nc));                   // 入队继续扩展
            }
        }
    }
    return -1;  // 不可达（队列耗尽仍没碰到终点，说明起点与终点不连通）
}

QVector<QPoint> Maze::getPath() const
{
    // BFS找S到E的最短路径，记录父节点用于回溯
    // 与 computePathLength 类似，但这里额外用 parent 矩阵记住“每个格子是从哪个格子走过来的”，
    // 到达终点后沿 parent 逆推，即可还原出整条最短路径。
    QVector<QPoint> path;  // 最终返回的路径（会在回溯阶段填充）
    // parent[r][c] 保存 (r,c) 的前驱格子；初值 (-1,-1) 表示“暂无前驱”。
    QVector<QVector<QPoint>> parent(m_size,
        QVector<QPoint>(m_size, QPoint(-1, -1)));
    QVector<QVector<bool>> visited(m_size,
        QVector<bool>(m_size, false));  // 访问标记，防止重复入队
    QQueue<QPoint> q;
    int dirs[4][2] = {{-1,0},{1,0},{0,-1},{0,1}};

    visited[m_start.x()][m_start.y()] = true;  // 起点标记已访问
    q.enqueue(m_start);                         // 起点入队

    while (!q.isEmpty()) {
        QPoint cur = q.dequeue();
        if (cur == m_end) {
            // 回溯路径（不含起点和终点）
            // 从终点的前驱开始，沿 parent 链一路往回走，直到遇到起点为止。
            QPoint p = parent[cur.x()][cur.y()];
            // 循环条件：p 有效（x>=0，即存在前驱）且 p 不是起点。
            // 因此起点本身不会被加入；而循环从“终点的前驱”开始，终点也不会被加入。
            while (p.x() >= 0 && !(p == m_start)) {
                path.prepend(p);            // prepend 头插：因为是逆序回溯，头插能得到从起点到终点的正序
                p = parent[p.x()][p.y()];   // 继续往前一格回溯
            }
            return path;  // 返回的路径已排除起点与终点，只含中间经过的格子
        }
        for (int d = 0; d < 4; ++d) {   // 标准 BFS 扩展
            int nr = cur.x() + dirs[d][0];
            int nc = cur.y() + dirs[d][1];
            if (nr >= 0 && nr < m_size && nc >= 0 && nc < m_size
                && !visited[nr][nc] && m_grid[nr][nc] != Wall) {
                visited[nr][nc] = true;   // 标记已访问
                parent[nr][nc] = cur;     // 记录：邻居是从 cur 走过来的
                q.enqueue(QPoint(nr, nc));
            }
        }
    }
    return path;  // 若终点不可达，队列走空后返回空路径
}

int Maze::countBranches() const
{
    // 计算迷宫的平均分支度：每个非墙壁格子的平均邻居数
    // 分支度越高，迷宫越复杂，资源收集路径的选择越多
    // “度数”即图论中一个节点的相邻可通行格数量：1=死胡同，2=直路/拐弯，3=丁字路口，4=十字路口。
    int dirs[4][2] = {{-1,0},{1,0},{0,-1},{0,1}};
    int totalBranches = 0;   // 累加所有非墙格子的度数之和
    int pathCellCount = 0;   // 统计非墙格子的总数
    for (int r = 0; r < m_size; ++r) {
        for (int c = 0; c < m_size; ++c) {
            if (m_grid[r][c] == Wall) continue;  // 跳过墙
            ++pathCellCount;                      // 非墙格计数 +1
            int choices = 0;                      // 当前格子的可通行邻居数（度数）
            for (int d = 0; d < 4; ++d) {
                int nr = r + dirs[d][0];
                int nc = c + dirs[d][1];
                if (nr >= 0 && nr < m_size && nc >= 0 && nc < m_size
                    && m_grid[nr][nc] != Wall)
                    ++choices;                    // 有一个可通行邻居 → 度数 +1
            }
            totalBranches += choices;             // 把当前格的度数累加进总和
        }
    }
    if (pathCellCount == 0) return 0;  // 没有任何可通行格（避免下面除以 0）
    // 返回每个路径格子的平均度数
    // (double) 强制转换保证做的是浮点除法，qRound 再把结果四舍五入为整数。
    return qRound((double)totalBranches / pathCellCount);
}

QString Maze::toString() const
{
    // 将迷宫序列化为字符串，格式：
    // 格子矩阵(逗号分隔列,分号分隔行)|起点行,起点列|终点行,终点列|C金币坐标;T陷阱坐标;
    // 举例（3x3 简化）："1,0,1;0,1,0;1,0,1|0,0|2,2|C1,1;T0,2;"
    //   竖线 | 把整个字符串分成 4 段：网格 / 起终点 / （历史遗留的分隔）/ 金币陷阱列表。
    QStringList rows;  // 保存每一行序列化后的字符串
    for (int r = 0; r < m_size; ++r) {
        QStringList cols;  // 保存当前行中每一列的数字字符串
        for (int c = 0; c < m_size; ++c) {
            // 把枚举值强转成 int 再转成字符串，例如 Wall→"0"、Path→"1"。
            cols.append(QString::number((int)m_grid[r][c]));
        }
        rows.append(cols.join(","));  // 一行内各列用逗号连接，如 "1,0,1"
    }
    QString data = rows.join(";");  // 各行之间用分号连接，得到完整网格串
    // 追加起点、终点坐标段：格式 "|起点行,起点列|终点行,终点列|"。
    // %1~%4 是占位符，依次被后面的 .arg(...) 填充。
    data += QString("|%1,%2|%3,%4|")
                .arg(m_start.x()).arg(m_start.y())
                .arg(m_end.x()).arg(m_end.y());
    // 依次追加每个金币坐标，以 'C' 前缀标识，用分号结尾，如 "C1,1;"。
    for (auto &p : m_coins)
        data += QString("C%1,%2;").arg(p.x()).arg(p.y());
    // 依次追加每个陷阱坐标，以 'T' 前缀标识，如 "T0,2;"。
    for (auto &p : m_traps)
        data += QString("T%1,%2;").arg(p.x()).arg(p.y());
    return data;  // 返回拼接好的完整序列化字符串
}

void Maze::fromString(const QString &data)
{
    // 从字符串反序列化迷宫，与toString()格式对应
    // 先用竖线 | 把字符串拆成若干段，parts[0]=网格，parts[1]=起终点坐标，其余段=金币陷阱。
    QStringList parts = data.split('|');
    if (parts.size() < 2) return;  // 段数不足，说明数据不完整/非法，直接放弃解析

    // 解析格子矩阵
    QStringList rows = parts[0].split(';');  // 网格段按分号拆成若干“行”
    m_size = rows.size();                     // 行数即迷宫尺寸
    m_grid.resize(m_size);                    // 为网格矩阵分配 m_size 行
    for (int r = 0; r < m_size; ++r) {
        m_grid[r].resize(m_size);             // 每行分配 m_size 列
        QStringList cols = rows[r].split(',');// 该行按逗号拆成各列的数字字符串
        for (int c = 0; c < m_size; ++c) {
            // 把字符串转回整数，再强转为 CellType 枚举，写入网格。
            m_grid[r][c] = (CellType)cols[c].toInt();
        }
    }

    // 解析起点和终点坐标
    if (parts.size() >= 2) {
        QStringList se = parts[1].split(',');  // 起终点段形如 "起行,起列|终行,终列"，
                                               // 但因为 | 已在上面被 split 掉，这里 parts[1] 实为 "起行,起列"，
                                               // parts[2] 实为 "终行,终列"。此处按逗号拆分后判断长度。
        if (se.size() >= 4) {                  // 仅当拆出至少 4 个数字时才认为起终点都完整
            m_start = QPoint(se[0].toInt(), se[1].toInt());  // 前两个数 → 起点(行,列)
            m_end = QPoint(se[2].toInt(), se[3].toInt());    // 后两个数 → 终点(行,列)
        }
    }

    // 解析金币和陷阱列表
    m_coins.clear();  // 先清空，避免与旧数据叠加
    m_traps.clear();
    // 从第 2 段开始都可能是金币/陷阱数据段，逐段遍历。
    for (int i = 2; i < parts.size(); ++i) {
        if (parts[i].isEmpty()) continue;  // 跳过空段
        // 一段里可能包含多个以分号分隔的条目；SkipEmptyParts 会忽略拆分产生的空串。
        QStringList items = parts[i].split(';', Qt::SkipEmptyParts);
        for (const QString &item : items) {
            if (item.startsWith('C')) {          // 'C' 前缀 → 金币
                QStringList xy = item.mid(1).split(',');  // mid(1) 去掉首字母 'C'，再按逗号拆出坐标
                if (xy.size() >= 2)
                    m_coins.append(QPoint(xy[0].toInt(), xy[1].toInt()));  // 记录金币坐标
            } else if (item.startsWith('T')) {   // 'T' 前缀 → 陷阱
                QStringList xy = item.mid(1).split(',');
                if (xy.size() >= 2)
                    m_traps.append(QPoint(xy[0].toInt(), xy[1].toInt()));  // 记录陷阱坐标
            }
        }
    }
}
