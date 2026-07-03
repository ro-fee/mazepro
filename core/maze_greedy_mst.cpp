// ============================================================================
// 文件：maze_greedy_mst.cpp
// 作用：实现"贪心(MST)"迷宫生成算法，采用【随机化 Kruskal 最小生成树】方法。
//
// 【算法核心思想】
//   把迷宫抽象成一张图：每个"单元格"是一个顶点，相邻两个单元格之间的那堵墙是一条"边"。
//   要得到一棵覆盖所有单元格的生成树(完美迷宫)，Kruskal 的做法是：
//     1. 列出所有的边(墙)。
//     2. 随机打乱这些边的顺序（"随机化"体现在此，相当于给每条边一个随机权重）。
//     3. 依次考察每条边：若它连接的两个单元格当前还不连通，就"选用"这条边——
//        打通这堵墙，并把两个单元格所在的集合合并；若已连通则跳过（否则会形成环）。
//   处理完所有边后，恰好选出 (V-1) 条边，把 V 个单元格连成一棵无环连通树。
//
// 【并查集(Union-Find)】
//   为了 O(近似常数) 地判断"两个单元格是否已连通"，使用并查集：
//     - parent[i] 记录节点 i 的父亲，同一集合的节点最终指向同一个根。
//     - find(x)：顺着 parent 找到根；本实现用"路径压缩"把沿途节点直接挂到更高层，压平树高。
//     - unite(a,b)：把 a 的根挂到 b 的根下，合并两个集合。
//
// 【坐标与编号的换算】
//   迷宫矩阵是 m_size×m_size。真正的单元格在奇数坐标 (1,1),(1,3),...；
//   把它们压缩到一个 cellRows×cellCols 的"单元格网格"里，单元格网格坐标 (rr,cc)
//   对应迷宫坐标 (1+rr*2, 1+cc*2)。并查集用一维编号 id = rr*cellCols + cc 表示每个单元格。
//   相邻两单元格中间的墙坐标 = 两单元格迷宫坐标的中点。
//
// 【结果性质】选出的边构成生成树 => 连通且无环，即完美迷宫。视觉上分叉均匀、风格自然。
// 【复杂度】边数 E≈2V，排序改为洗牌 O(E)，并查集近似 O(E·α)，整体约 O(V)=O(n²)。
// ============================================================================

#include "maze_greedy_mst.h"
#include <QQueue>             // （历史遗留头文件，本实现未直接使用队列）
#include <QMap>               // （历史遗留头文件）
#include <QRandomGenerator>   // 随机打乱边的顺序
#include <algorithm>          // 提供 std::swap（洗牌交换元素）

// 构造函数：无需额外初始化
MazeGreedyMST::MazeGreedyMST() {}

// 迷宫生成入口函数（重写基类 Maze::generate）
void MazeGreedyMST::generate(int size, int coinCount, int trapCount)
{
    // 确保迷宫尺寸为奇数（保证有完整的单元格和墙壁）
    int n = (size % 2 == 0) ? size + 1 : size;
    m_size = n;          // 保存边长
    clearSteps();        // 清空生成步骤（动画回放用）
    m_coins.clear();     // 清空旧金币
    m_traps.clear();     // 清空旧陷阱

    // 初始状态：全部为墙壁
    // Kruskal 从"全是墙"开始，之后只通过打通被选中的边来开辟通路。
    m_grid.resize(n);
    for (int r = 0; r < n; ++r) {
        m_grid[r].resize(n);
        for (int c = 0; c < n; ++c)
            m_grid[r][c] = Wall;
    }

    // 在奇数坐标创建单元格（迷宫中的可通行格子）
    // 双重循环步长为 2，只把 (奇数行, 奇数列) 的格子挖成通路 => 它们就是图中的"顶点"。
    // 此时这些单元格彼此孤立（中间都被偶数坐标的墙隔开），等待 Kruskal 逐步连通。
    for (int r = 1; r < n; r += 2)
        for (int c = 1; c < n; c += 2)
            m_grid[r][c] = Path;

    // 设置起点（左上边界）和终点（右下边界）
    // 先把两个开口置为 Path，等生成完成后再改成 Start/End 标记（见下方）。
    m_start = QPoint(1, 0);
    m_end = QPoint(n - 2, n - 1);
    m_grid[1][0] = Path;
    m_grid[n - 2][n - 1] = Path;

    // 使用随机化Kruskal算法生成迷宫（核心步骤）
    generateRandomizedKruskal();

    // 标记起点和终点（覆盖上面临时置的 Path）
    m_grid[1][0] = Start;
    m_grid[n - 2][n - 1] = End;

    // 在路径上随机放置金币和陷阱（基类实现）
    placeCoinsAndTraps(coinCount, trapCount);
}

// 随机化 Kruskal 算法的具体实现
void MazeGreedyMST::generateRandomizedKruskal()
{
    // 单元格网格的维度
    // 例如11x11的迷宫有 (11-1)/2 = 5 行单元格
    // 迷宫矩阵中奇数坐标才是单元格：坐标 1,3,...,m_size-2 共 (m_size-1)/2 个。
    int cellRows = (m_size - 1) / 2;
    int cellCols = (m_size - 1) / 2;

    // 收集所有可能的墙（相邻单元格之间的墙壁）
    // 每条边存储：两个相邻单元格的坐标 和 它们之间的墙壁位置
    struct Edge {
        int r1, c1, r2, c2;   // 两个单元格在"单元格网格"中的坐标（不是迷宫矩阵坐标）
        int wr, wc;            // 它们之间那堵墙在迷宫矩阵中的实际位置（偶数坐标）
    };
    QVector<Edge> edges;

    // 遍历每个单元格，只向"右"和"下"登记边，避免同一堵墙被两个单元格重复登记。
    for (int rr = 0; rr < cellRows; ++rr) {
        for (int cc = 0; cc < cellCols; ++cc) {
            int cr = 1 + rr * 2;   // 当前单元格的迷宫行坐标（单元格网格->迷宫矩阵的换算）
            int cc2 = 1 + cc * 2;  // 当前单元格的迷宫列坐标
            // 右侧邻居的墙壁
            // 右邻单元格网格坐标 (rr, cc+1)；中间墙在同一行、列 +1（cc2+1，偶数列）。
            if (cc + 1 < cellCols) {
                edges.append({rr, cc, rr, cc + 1, cr, cc2 + 1});
            }
            // 下方邻居的墙壁
            // 下邻单元格网格坐标 (rr+1, cc)；中间墙在行 +1（cr+1，偶数行）、同一列。
            if (rr + 1 < cellRows) {
                edges.append({rr, cc, rr + 1, cc, cr + 1, cc2});
            }
        }
    }

    // 随机打乱边顺序（Kruskal算法的随机化变体）
    // 这样生成的迷宫具有随机性，而非固定的模式
    // 又一次 Fisher-Yates 洗牌：从末尾往前，位置 i 与 [0,i] 中随机位置 j 交换。
    // 打乱后按顺序处理边，等价于给每条边随机权重再按权重升序处理，从而得到随机的生成树。
    for (int i = edges.size() - 1; i > 0; --i) {
        int j = QRandomGenerator::global()->bounded(i + 1);
        std::swap(edges[i], edges[j]);
    }

    // 并查集（Union-Find）数据结构
    // 用于追踪哪些单元格已经连通，避免形成环
    // 一维数组 parent 大小为单元格总数；初始时每个单元格自成一个集合（parent[i]=i，各自为根）。
    QVector<int> parent(cellRows * cellCols);
    for (int i = 0; i < parent.size(); ++i) parent[i] = i;

    // 查找操作（带路径压缩优化）
    // 用 lambda 就地定义，[&] 表示按引用捕获外部变量（此处捕获 parent）。
    // 循环沿 parent 上溯直到找到根(parent[x]==x)。
    auto find = [&](int x) -> int {
        while (parent[x] != x) {
            parent[x] = parent[parent[x]];  // 路径压缩：让 x 直接指向"祖父"，逐步把树压平，后续查找更快
            x = parent[x];                  // 继续向上，直到到达根
        }
        return x;
    };

    // 合并操作
    // 找到两个节点各自的根；若根不同说明分属两个集合，把 ra 的根挂到 rb 下即完成合并。
    auto unite = [&](int a, int b) {
        int ra = find(a), rb = find(b);
        if (ra != rb) parent[ra] = rb;
    };

    // Kruskal算法主循环
    // 遍历每条边，如果两个单元格尚未连通，则打通它们之间的墙壁
    for (const Edge &e : edges) {
        // 把二维的单元格网格坐标压成一维编号：id = 行 * 每行列数 + 列。
        int id1 = e.r1 * cellCols + e.c1;
        int id2 = e.r2 * cellCols + e.c2;
        // 两端根不同 => 尚未连通 => 采用这条边不会成环，予以打通。
        if (find(id1) != find(id2)) {
            unite(id1, id2);            // 合并两个集合，标记它们从此连通
            m_grid[e.wr][e.wc] = Path;  // 打通墙壁：把中间那堵墙(偶数坐标)改成通路
            addStep(e.wr, e.wc, QString("MST: 打通墙壁 (%1,%2)").arg(e.wr).arg(e.wc));
        }
        // 若两端已连通，则跳过这条边（打通它会形成环，违反"树"的要求）。
    }
}
