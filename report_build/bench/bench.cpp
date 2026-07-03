// bench.cpp — MazeGame 六算法的纯标准库等价移植与实测（不依赖 Qt）。
// 逻辑严格对照 core/*.cpp；随机数用固定种子的 mt19937 以保证可复现。
// 编译: g++ -std=c++17 -O2 bench.cpp -o bench
#include <vector>
#include <array>
#include <utility>
#include <random>
#include <queue>
#include <cmath>
#include <chrono>
#include <cstdio>
#include <string>
#include <climits>
#include <algorithm>

using std::vector;
using Grid = vector<vector<int>>;
using Pt = std::pair<int,int>;   // (row, col)

enum { Wall=0, Path=1, Start=2, End=3, Coin=4, Trap=5, Boss=6 };

// ---- 全局随机数发生器（固定种子，可复现）----
static std::mt19937 g_rng(20245616u);
static inline int bounded(int n){                 // 等价 QRandomGenerator::bounded(n) -> [0,n)
    return std::uniform_int_distribution<int>(0, n-1)(g_rng);
}
static inline void reseed(unsigned s){ g_rng.seed(s); }

// ============================================================
//  公共容器：迷宫对象（对应 core/maze_base.* 的数据与工具函数）
// ============================================================
struct Maze {
    int n = 0;
    Grid grid;
    Pt start{0,0}, end{0,0};
    vector<Pt> coins, traps;
    long long steps = 0;          // 对应 m_steps.size()，即 addStep 调用次数

    void addStep(){ ++steps; }

    // 对应 placeCoinsAndTraps：收集 Path 格，洗牌后先放金币再放陷阱
    void placeCoinsAndTraps(int coinCount, int trapCount){
        vector<Pt> pathCells;
        for(int r=0;r<n;++r) for(int c=0;c<n;++c)
            if(grid[r][c]==Path) pathCells.push_back({r,c});
        for(int i=(int)pathCells.size()-1;i>0;--i)
            std::swap(pathCells[i], pathCells[bounded(i+1)]);
        int maxEach = (int)pathCells.size()/2;
        int idx=0;
        int ac = std::min(coinCount, maxEach);
        for(int i=0;i<ac;++i){ Pt p=pathCells[idx++]; grid[p.first][p.second]=Coin; coins.push_back(p); }
        int at = std::min(trapCount, maxEach);
        for(int i=0;i<at;++i){ Pt p=pathCells[idx++]; grid[p.first][p.second]=Trap; traps.push_back(p); }
    }
    void initWalls(int size){
        n = (size%2==0)? size+1 : size;
        grid.assign(n, vector<int>(n, Wall));
        coins.clear(); traps.clear(); steps=0;
    }
};

// ---- 迷宫质量指标（对应 maze_base.cpp）----
static bool isConnected(const Maze& m){
    vector<vector<char>> vis(m.n, vector<char>(m.n,0));
    static const int dr[4]={-1,1,0,0}, dc[4]={0,0,-1,1};
    std::queue<Pt> q; q.push(m.start); vis[m.start.first][m.start.second]=1;
    while(!q.empty()){ auto [r,c]=q.front(); q.pop();
        for(int d=0;d<4;++d){ int nr=r+dr[d], nc=c+dc[d];
            if(nr>=0&&nr<m.n&&nc>=0&&nc<m.n&&!vis[nr][nc]&&m.grid[nr][nc]!=Wall){
                vis[nr][nc]=1; q.push({nr,nc}); } } }
    return vis[m.end.first][m.end.second]!=0;
}
static bool hasUniquePath(const Maze& m){       // 完美迷宫是树: edges==nodes-1
    int nodes=0, edges=0; static const int dr[4]={-1,1,0,0}, dc[4]={0,0,-1,1};
    for(int r=0;r<m.n;++r) for(int c=0;c<m.n;++c){
        if(m.grid[r][c]==Wall) continue; ++nodes;
        for(int d=0;d<4;++d){ int nr=r+dr[d], nc=c+dc[d];
            if(nr>=0&&nr<m.n&&nc>=0&&nc<m.n&&m.grid[nr][nc]!=Wall) ++edges; } }
    edges/=2; return edges==nodes-1;
}
static int computePathLength(const Maze& m){    // 起点->终点 BFS 最短步数
    vector<vector<int>> dist(m.n, vector<int>(m.n,-1));
    static const int dr[4]={-1,1,0,0}, dc[4]={0,0,-1,1};
    std::queue<Pt> q; dist[m.start.first][m.start.second]=0; q.push(m.start);
    while(!q.empty()){ auto [r,c]=q.front(); q.pop();
        if(r==m.end.first&&c==m.end.second) return dist[r][c];
        for(int d=0;d<4;++d){ int nr=r+dr[d], nc=c+dc[d];
            if(nr>=0&&nr<m.n&&nc>=0&&nc<m.n&&dist[nr][nc]==-1&&m.grid[nr][nc]!=Wall){
                dist[nr][nc]=dist[r][c]+1; q.push({nr,nc}); } } }
    return -1;
}
static double avgBranches(const Maze& m){       // 平均分支度（每个通路格的可走方向数均值）
    static const int dr[4]={-1,1,0,0}, dc[4]={0,0,-1,1};
    long long tot=0; int cnt=0;
    for(int r=0;r<m.n;++r) for(int c=0;c<m.n;++c){
        if(m.grid[r][c]==Wall) continue; ++cnt; int ch=0;
        for(int d=0;d<4;++d){ int nr=r+dr[d], nc=c+dc[d];
            if(nr>=0&&nr<m.n&&nc>=0&&nc<m.n&&m.grid[nr][nc]!=Wall) ++ch; }
        tot+=ch; }
    return cnt? (double)tot/cnt : 0.0;
}
// 度数分布：死胡同(度=1) 与 岔路口(度>=3) 计数——真正区分各算法结构的指标
static void degreeStats(const Maze& m, int& deadEnds, int& junctions){
    static const int dr[4]={-1,1,0,0}, dc[4]={0,0,-1,1};
    deadEnds=0; junctions=0;
    for(int r=0;r<m.n;++r) for(int c=0;c<m.n;++c){
        if(m.grid[r][c]==Wall) continue; int ch=0;
        for(int d=0;d<4;++d){ int nr=r+dr[d], nc=c+dc[d];
            if(nr>=0&&nr<m.n&&nc>=0&&nc<m.n&&m.grid[nr][nc]!=Wall) ++ch; }
        if(ch==1) ++deadEnds; else if(ch>=3) ++junctions;
    }
}
// ============================================================
//  生成算法 1：回溯法 DFS（对应 maze_backtrack.cpp）
// ============================================================
struct DFSGen {
    Maze* m;
    bool inBounds(int r,int c){ return r>0 && r<m->n-1 && c>0 && c<m->n-1; }
    void dfs(int row,int col){
        m->grid[row][col]=Path; m->addStep();
        static const int dirs[4][2]={{-2,0},{2,0},{0,-2},{0,2}};
        static const int walls[4][2]={{-1,0},{1,0},{0,-1},{0,1}};
        int order[4]={0,1,2,3};
        for(int i=3;i>0;--i){ int j=bounded(i+1); std::swap(order[i],order[j]); }
        for(int k=0;k<4;++k){ int d=order[k];
            int nr=row+dirs[d][0], nc=col+dirs[d][1];
            int wr=row+walls[d][0], wc=col+walls[d][1];
            if(inBounds(nr,nc) && m->grid[nr][nc]==Wall){
                m->grid[wr][wc]=Path; m->addStep(); dfs(nr,nc);
            }
        }
    }
};
static void genDFS(Maze& mz, int size, int coinCount, int trapCount){
    mz.initWalls(size); int n=mz.n;
    DFSGen g{&mz}; g.dfs(1,1);
    mz.start={1,0}; mz.end={n-2,n-1}; mz.grid[1][0]=Start; mz.grid[n-2][n-1]=End;
    if(mz.end.second-1>=0 && mz.grid[mz.end.first][mz.end.second-1]==Wall)
        mz.grid[mz.end.first][mz.end.second-1]=Path;
    mz.placeCoinsAndTraps(coinCount, trapCount);
}

// ============================================================
//  生成算法 2：贪心 随机化 Kruskal + 并查集（对应 maze_greedy_mst.cpp）
// ============================================================
static void genKruskal(Maze& mz, int size, int coinCount, int trapCount){
    mz.initWalls(size); int n=mz.n;
    for(int r=1;r<n;r+=2) for(int c=1;c<n;c+=2) mz.grid[r][c]=Path;
    mz.start={1,0}; mz.end={n-2,n-1}; mz.grid[1][0]=Path; mz.grid[n-2][n-1]=Path;

    int cellRows=(n-1)/2, cellCols=(n-1)/2;
    struct Edge{ int r1,c1,r2,c2,wr,wc; };
    vector<Edge> edges;
    for(int rr=0;rr<cellRows;++rr) for(int cc=0;cc<cellCols;++cc){
        int cr=1+rr*2, cc2=1+cc*2;
        if(cc+1<cellCols) edges.push_back({rr,cc,rr,cc+1,cr,cc2+1});
        if(rr+1<cellRows) edges.push_back({rr,cc,rr+1,cc,cr+1,cc2});
    }
    for(int i=(int)edges.size()-1;i>0;--i) std::swap(edges[i], edges[bounded(i+1)]);

    vector<int> parent(cellRows*cellCols);
    for(int i=0;i<(int)parent.size();++i) parent[i]=i;
    auto find=[&](int x){ while(parent[x]!=x){ parent[x]=parent[parent[x]]; x=parent[x]; } return x; };
    auto unite=[&](int a,int b){ int ra=find(a),rb=find(b); if(ra!=rb) parent[ra]=rb; };
    for(const Edge&e:edges){
        int id1=e.r1*cellCols+e.c1, id2=e.r2*cellCols+e.c2;
        if(find(id1)!=find(id2)){ unite(id1,id2); mz.grid[e.wr][e.wc]=Path; mz.addStep(); }
    }
    mz.grid[1][0]=Start; mz.grid[n-2][n-1]=End;
    mz.placeCoinsAndTraps(coinCount, trapCount);
}
// ============================================================
//  生成算法 3：分治法（对应 maze_divide_conquer.cpp）
// ============================================================
struct DivGen {
    Maze* m;
    void divide(int r1,int c1,int r2,int c2){
        int h=r2-r1+1, w=c2-c1+1;
        bool canH=(h>=3), canV=(w>=3);
        if(!canH && !canV) return;
        bool horizontal;
        if(!canH) horizontal=false;
        else if(!canV) horizontal=true;
        else if(h>w*2) horizontal=true;
        else if(w>h*2) horizontal=false;
        else horizontal=(bounded(2)==0);

        if(horizontal){
            int numWalls=(h-1)/2;
            int wallRow=r1+1+bounded(numWalls)*2;
            int numCells=(w+1)/2;
            int gapCol=c1+bounded(numCells)*2;
            for(int c=c1;c<=c2;++c) m->grid[wallRow][c]=Wall;
            m->grid[wallRow][gapCol]=Path; m->addStep();
            divide(r1,c1,wallRow-1,c2);
            divide(wallRow+1,c1,r2,c2);
        } else {
            int numWalls=(w-1)/2;
            int wallCol=c1+1+bounded(numWalls)*2;
            int numCells=(h+1)/2;
            int gapRow=r1+bounded(numCells)*2;
            for(int r=r1;r<=r2;++r) m->grid[r][wallCol]=Wall;
            m->grid[gapRow][wallCol]=Path; m->addStep();
            divide(r1,c1,r2,wallCol-1);
            divide(r1,wallCol+1,r2,c2);
        }
    }
};
static void genDivide(Maze& mz, int size, int coinCount, int trapCount){
    mz.initWalls(size); int n=mz.n;
    for(int r=0;r<n;++r) for(int c=0;c<n;++c)
        mz.grid[r][c] = (r==0||r==n-1||c==0||c==n-1)? Wall : Path;
    mz.start={1,0}; mz.end={n-2,n-1}; mz.grid[1][0]=Start; mz.grid[n-2][n-1]=End;
    DivGen g{&mz}; g.divide(1,1,n-2,n-2);
    mz.placeCoinsAndTraps(coinCount, trapCount);
}

// ============================================================
//  生成算法 4：分支限界 随机生长树（对应 maze_branch_bound.cpp）
// ============================================================
struct BBGen {
    Maze* m;
    vector<Pt> getNeighbors(int row,int col){
        vector<Pt> res; static const int dirs[4][2]={{-2,0},{2,0},{0,-2},{0,2}};
        int order[4]={0,1,2,3};
        for(int i=3;i>0;--i){ int j=bounded(i+1); std::swap(order[i],order[j]); }
        for(int k=0;k<4;++k){ int d=order[k];
            int nr=row+dirs[d][0], nc=col+dirs[d][1];
            if(nr>0&&nr<m->n-1&&nc>0&&nc<m->n-1) res.push_back({nr,nc});
        }
        return res;
    }
    void grow(){
        vector<Pt> frontier; frontier.push_back({1,1});
        m->grid[1][1]=Path; m->addStep();
        while(!frontier.empty()){
            int idx=bounded((int)frontier.size());
            Pt cur=frontier[idx];
            auto nbs=getNeighbors(cur.first,cur.second);
            vector<Pt> unvis;
            for(auto&nb:nbs) if(m->grid[nb.first][nb.second]==Wall) unvis.push_back(nb);
            if(unvis.empty()){ frontier.erase(frontier.begin()+idx); continue; }
            Pt cell=unvis[bounded((int)unvis.size())];
            int wr=(cur.first+cell.first)/2, wc=(cur.second+cell.second)/2;
            m->grid[wr][wc]=Path; m->grid[cell.first][cell.second]=Path; m->addStep();
            frontier.push_back(cell);
            bool hasMore=false;
            for(auto&nb:getNeighbors(cur.first,cur.second))
                if(m->grid[nb.first][nb.second]==Wall){ hasMore=true; break; }
            if(!hasMore) frontier.erase(frontier.begin()+idx);
        }
    }
};
static void genBranchBound(Maze& mz, int size, int coinCount, int trapCount){
    mz.initWalls(size); int n=mz.n;
    BBGen g{&mz}; g.grow();
    mz.start={1,0}; mz.end={n-2,n-1}; mz.grid[1][0]=Start; mz.grid[n-2][n-1]=End;
    if(mz.end.second-1>=0 && mz.grid[mz.end.first][mz.end.second-1]==Wall)
        mz.grid[mz.end.first][mz.end.second-1]=Path;
    mz.placeCoinsAndTraps(coinCount, trapCount);
}
// ============================================================
//  求解算法 5：树形动态规划 最优资源路径（严格对应 dp_resource.cpp）
//  迷宫由生成算法保证是一棵树，故用树形 DP：BFS 建树(深度+父节点) → 标记起点到终点
//  的唯一主干道 → 按 BFS 逆序做一趟后序遍历，计算每个子树的最优净收益 bestVal：
//    · 主干道上的子节点必经，价值无条件计入；
//    · 侧枝子节点仅当子树净收益 > 0 才计入（弊大于利则跳过）。
//  返回 {maxValue, nodes}；nodes 为树节点数(=非墙格数)，体现 O(V) 线性代价。
// ============================================================
struct DPResult { long long maxValue; int nodes; bool ok; };
static DPResult solveDP(const Maze& mz, int coinValue, int trapValue){
    DPResult R{LLONG_MIN,0,false};
    int n=mz.n; if(n==0) return R;
    const Grid& grid=mz.grid;
    int sr=mz.start.first, sc=mz.start.second, er=mz.end.first, ec=mz.end.second;
    static const int dr[4]={-1,1,0,0}, dc[4]={0,0,-1,1};

    // ---- 第一步：BFS 建树，求各格深度与父节点，并记录访问顺序 ----
    vector<vector<int>> depth(n, vector<int>(n,-1));
    vector<vector<Pt>> parent(n, vector<Pt>(n, {-1,-1}));
    vector<Pt> bfsOrder; std::queue<Pt> q;
    q.push(mz.start); depth[sr][sc]=0; bfsOrder.push_back(mz.start);
    while(!q.empty()){ auto [r,c]=q.front(); q.pop();
        for(int d=0;d<4;++d){ int nr=r+dr[d], nc=c+dc[d];
            if(nr>=0&&nr<n&&nc>=0&&nc<n&&depth[nr][nc]==-1&&grid[nr][nc]!=Wall){
                depth[nr][nc]=depth[r][c]+1; parent[nr][nc]={r,c};
                bfsOrder.push_back({nr,nc}); q.push({nr,nc}); } } }
    if(depth[er][ec]==-1) return R;   // 终点不可达

    // ---- 第二步：从终点沿父节点回溯，标记起点→终点唯一主干道 ----
    vector<vector<char>> onMain(n, vector<char>(n,0));
    { Pt cur={er,ec}; int safety=0;
      while(!(cur.first==-1&&cur.second==-1) && safety<n*n){
          ++safety; onMain[cur.first][cur.second]=1;
          if(cur.first==sr&&cur.second==sc) break;
          cur=parent[cur.first][cur.second]; } }

    // ---- 第三步：按 BFS 逆序做后序遍历 DP（从叶子到根，单趟即完成）----
    vector<vector<long long>> best(n, vector<long long>(n,0));
    for(int idx=(int)bfsOrder.size()-1; idx>=0; --idx){
        int r=bfsOrder[idx].first, c=bfsOrder[idx].second;
        long long cellVal=0;
        if(grid[r][c]==Coin) cellVal=coinValue;
        else if(grid[r][c]==Trap) cellVal=trapValue;
        best[r][c]=cellVal;
        for(int d=0;d<4;++d){ int nr=r+dr[d], nc=c+dc[d];
            if(nr<0||nr>=n||nc<0||nc>=n) continue;
            if(depth[nr][nc]<=depth[r][c]) continue;   // 只累加子节点
            if(onMain[nr][nc]) best[r][c]+=best[nr][nc];       // 主干道必经，全计入
            else if(best[nr][nc]>0) best[r][c]+=best[nr][nc];  // 侧枝仅正收益才进
        }
    }
    R.maxValue=best[sr][sc]; R.nodes=(int)bfsOrder.size(); R.ok=true;
    return R;
}

// ============================================================
//  求解算法 6：Boss 战斗（严格对应 boss_battle.cpp 的多 Boss 状态空间 BFS）
//  真实实现把局面编码为状态 (第几个Boss bi, 该Boss剩余血量 hp, 各技能冷却 cd)，
//  在状态空间上做 BFS（回合数即层数 → 天然最短），并用乐观下界剪枝：
//  若 已用回合 + ceil(剩余总血量/maxDmg) ≥ 已知最优解，则不再扩展该状态。
//  bossBFS()   —— 忠实移植 core 的状态空间 BFS，统计"被出队扩展的状态数"；
//  bruteForce()—— 朴素的技能序列穷举基线（不去重状态、按序列 DFS），用于对比：
//                 前者是多项式的 O(N·H·∏(cd+1))，后者是指数的 O(k^R)。
// ============================================================
struct Skill{ int damage; int cooldown; };
struct BossOut{ int minRounds; long long expanded; bool ok; };

// ---- 真实 core 算法：多 Boss 状态空间 BFS + 乐观下界剪枝 ----
static BossOut bossBFS(const vector<int>& bossHPs, const vector<Skill>& skills){
    BossOut O{INT_MAX,0,false};
    int N=(int)bossHPs.size(), S=(int)skills.size();
    if(N==0||S==0) return O;
    int maxDmg=0; for(auto&s:skills) maxDmg=std::max(maxDmg,s.damage);
    if(maxDmg<=0) return O;

    // 冷却状态的混合进制编码（对应 core 的 encode/decode/tick）
    vector<int> maxCD(S); for(int i=0;i<S;++i) maxCD[i]=skills[i].cooldown;
    vector<int> cdMul(S); int cdN=1;
    for(int i=0;i<S;++i){ cdMul[i]=cdN; cdN*=(maxCD[i]+1); }
    auto decode=[&](int v){ vector<int> cd(S);
        for(int i=0;i<S;++i){ cd[i]=v%(maxCD[i]+1); v/=(maxCD[i]+1); } return cd; };
    auto tick=[&](int cdState,int si){ vector<int> cd=decode(cdState);
        for(int i=0;i<S;++i) if(cd[i]>0&&i!=si) cd[i]--;
        cd[si]=maxCD[si];
        int v=0; for(int i=0;i<S;++i) v+=cd[i]*cdMul[i]; return v; };

    int maxHP=0; for(int hp:bossHPs) maxHP=std::max(maxHP,hp);
    int hpSlot=maxHP+1;
    auto mkey=[&](int bi,int hp,int cd){ return ((bi*hpSlot+std::max(0,hp))*cdN+cd); };

    long long totalKeys=(long long)N*hpSlot*cdN;
    vector<int> dist(totalKeys, INT_MAX);
    std::queue<int> q;
    int startKey=mkey(0,bossHPs[0],0);   // 冷却全 0 编码为 0
    dist[startKey]=0; q.push(startKey);

    long long expanded=0;
    while(!q.empty()){
        int key=q.front(); q.pop();
        int r=dist[key];
        int cd=key%cdN, tmp=key/cdN, hp=tmp%hpSlot, bi=tmp/hpSlot;
        ++expanded;                                   // 统计一次状态扩展
        if(r>=O.minRounds) continue;                  // 剪枝一：已不可能更优
        int remainHP=hp; for(int b=bi+1;b<N;++b) remainHP+=bossHPs[b];
        if(r+(int)std::ceil((double)remainHP/maxDmg)>=O.minRounds) continue; // 剪枝二：乐观下界
        vector<int> cdv=decode(cd);
        for(int si=0;si<S;++si){
            if(cdv[si]>0) continue;
            int nh=hp-skills[si].damage, ncd=tick(cd,si), nbi=bi, nr=r+1;
            if(nh<=0){
                if(bi+1>=N){ if(nr<O.minRounds) O.minRounds=nr; continue; }
                nbi=bi+1; nh=bossHPs[nbi];
            }
            int nkey=mkey(nbi,nh,ncd);
            if(nr<dist[nkey]){ dist[nkey]=nr; q.push(nkey); }
        }
    }
    O.expanded=expanded; O.ok=(O.minRounds!=INT_MAX);
    return O;
}

// ---- 对比基线：朴素技能序列穷举（不做状态去重，指数级）----
// 对单个 Boss 枚举所有可行的技能释放序列，统计访问的搜索结点数，展示"不编码状态、
// 不去重"时组合爆炸的规模，与上面的多项式状态 BFS 形成鲜明对比。
static BossOut bruteForce(int bossHP, const vector<Skill>& skills){
    BossOut O{INT_MAX,0,false};
    if(skills.empty()||bossHP<=0) return O;
    int maxDmg=0; for(auto&s:skills) maxDmg=std::max(maxDmg,s.damage);
    if(maxDmg<=0) return O;

    struct Node{ int hp,round; vector<int> cd; };
    vector<Node> stk;
    stk.push_back({bossHP,0,vector<int>(skills.size(),0)});
    long long expanded=0;
    const long long CAP=8000000;   // 安全上限，防指数爆炸卡死

    while(!stk.empty()){
        Node node=stk.back(); stk.pop_back();  // DFS 弹栈，O(1)
        ++expanded;
        if(expanded>=CAP){ O.expanded=CAP; O.ok=(O.minRounds!=INT_MAX); return O; }
        if(node.round>=O.minRounds) continue;  // 仅按当前最优回合数做基本界，不含状态去重
        for(int i=0;i<(int)skills.size();++i){
            if(node.cd[i]>0) continue;
            int newHP=node.hp-skills[i].damage, newRound=node.round+1;
            vector<int> ncd=node.cd; ncd[i]=skills[i].cooldown;
            for(auto&x:ncd) if(x>0) --x;
            if(newHP<=0){ if(newRound<O.minRounds) O.minRounds=newRound; }
            else stk.push_back({newHP,newRound,ncd});
        }
    }
    O.expanded=expanded; O.ok=(O.minRounds!=INT_MAX);
    return O;
}
// __APPEND_MAIN__
// ============================================================
//  测量主程序
// ============================================================
using Clock = std::chrono::high_resolution_clock;
static double ms_since(Clock::time_point t0){
    return std::chrono::duration<double,std::milli>(Clock::now()-t0).count();
}

using GenFn = void(*)(Maze&,int,int,int);
struct GenAlgo{ const char* name; GenFn fn; };

int main(){
    const GenAlgo gens[4] = {
        {"DFS",       genDFS},
        {"Kruskal",   genKruskal},
        {"Divide",    genDivide},
        {"BranchBound", genBranchBound},
    };
    const int sizes[] = {11,21,31,41,51,61,71,81};
    const int REPEAT = 20;          // 每个尺寸重复次数取均值

    // ---- 1) gen_time.csv：生成时间 vs 尺寸 ----
    {
        FILE* f=std::fopen("data/gen_time.csv","w");
        std::fprintf(f,"size,DFS,Kruskal,Divide,BranchBound\n");
        for(int s: sizes){
            double avg[4]={0,0,0,0};
            for(int a=0;a<4;++a){
                double acc=0;
                for(int rep=0;rep<REPEAT;++rep){
                    reseed(1000u + s*31u + rep);      // 固定可复现
                    Maze mz; auto t0=Clock::now();
                    gens[a].fn(mz, s, s/2, s/2);
                    acc += ms_since(t0);
                }
                avg[a]=acc/REPEAT;
            }
            std::fprintf(f,"%d,%.4f,%.4f,%.4f,%.4f\n",s,avg[0],avg[1],avg[2],avg[3]);
        }
        std::fclose(f);
        std::printf("[1] gen_time.csv done\n");
    }

    // ---- 2) gen_quality.csv：固定尺寸下质量指标 ----
    {
        const int S=41; const int Q=40;   // 41x41，重复 40 次统计
        FILE* f=std::fopen("data/gen_quality.csv","w");
        std::fprintf(f,"algo,path_len,dead_ends,junctions,avg_branches,unique_ratio,steps\n");
        for(int a=0;a<4;++a){
            double pl=0, br=0, uniq=0, stp=0, de=0, jc=0;
            for(int rep=0;rep<Q;++rep){
                reseed(5000u + a*97u + rep);
                Maze mz; gens[a].fn(mz,S,0,0);   // 不放金币陷阱，纯结构指标
                pl += computePathLength(mz);
                br += avgBranches(mz);
                uniq += hasUniquePath(mz)?1.0:0.0;
                stp += (double)mz.steps;
                int deadEnds, junctions; degreeStats(mz, deadEnds, junctions);
                de += deadEnds; jc += junctions;
            }
            std::fprintf(f,"%s,%.2f,%.2f,%.2f,%.3f,%.3f,%.1f\n",
                gens[a].name, pl/Q, de/Q, jc/Q, br/Q, uniq/Q, stp/Q);
        }
        std::fclose(f);
        std::printf("[2] gen_quality.csv done\n");
    }

    // ---- 3) dp_time.csv：树形 DP 求解时间 & 树节点数 vs 尺寸 ----
    {
        FILE* f=std::fopen("data/dp_time.csv","w");
        std::fprintf(f,"size,dp_time_ms,nodes\n");
        for(int s: sizes){
            double acc=0; double nodes=0; int cnt=0;
            for(int rep=0;rep<REPEAT;++rep){
                reseed(20000u + s*13u + rep);
                Maze mz; genDFS(mz, s, s, s);      // DFS 迷宫 + 金币/陷阱
                auto t0=Clock::now();
                DPResult r=solveDP(mz, 50, -30);
                acc += ms_since(t0);
                if(r.ok){ nodes += r.nodes; ++cnt; }
            }
            std::fprintf(f,"%d,%.4f,%.1f\n", s, acc/REPEAT, cnt? nodes/cnt:0.0);
        }
        std::fclose(f);
        std::printf("[3] dp_time.csv done\n");
    }

    // ---- 4) boss_bb.csv：状态空间 BFS vs 朴素穷举 扩展结点数 vs Boss 血量 ----
    {
        // 技能集：与游戏默认一致（普通攻击 dmg5/cd0，大招 dmg10/cd2），再加一个中招
        vector<Skill> skills = {{5,0},{10,2},{8,1}};
        FILE* f=std::fopen("data/boss_bb.csv","w");
        std::fprintf(f,"boss_hp,bb_expanded,brute_expanded,min_rounds,bb_time_ms,brute_time_ms\n");
        for(int hp=20; hp<=120; hp+=10){
            // 真实 core 算法：单 Boss 视为长度为 1 的 Boss 列表，走多 Boss 状态空间 BFS
            vector<int> bosses = {hp};
            auto t0=Clock::now();  BossOut bb=bossBFS(bosses,skills);
            double tbb=ms_since(t0);
            // 对比基线：朴素技能序列穷举（指数级）
            auto t1=Clock::now();  BossOut bf=bruteForce(hp,skills);
            double tbf=ms_since(t1);
            std::fprintf(f,"%d,%lld,%lld,%d,%.4f,%.4f\n",
                hp, bb.expanded, bf.expanded, bb.minRounds, tbb, tbf);
        }
        std::fclose(f);
        std::printf("[4] boss_bb.csv done\n");
    }

    std::printf("ALL DONE\n");
    return 0;
}
