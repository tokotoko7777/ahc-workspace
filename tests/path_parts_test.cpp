// GNU C++23. 独立な時刻別 DP、予約した列の総走査、頂点 BFS、辺交換後の閉包と突合。
#include "../library/space-time-bfs.hpp"
#include "../library/grid-flood64.hpp"
#include "../library/lowlink.hpp"

#include <array>
#include <cassert>
#include <climits>
#include <iostream>
#include <queue>
#include <random>
#include <vector>

namespace {
using namespace std;
using Graph = vector<vector<int>>;
mt19937 rng(7152026);
int pick(int n) { return int(rng() % n); }

void time_paths() {
    SpaceTimeBfs bfs;
    const Graph line{{0,1}, {0,2}, {1}};
    auto enter = [](int v, int t){ return v != 1 || t >= 7; };
    auto step = [](int, int, int){ return true; };
    assert(bfs.find(line, 0, 2, 5, 8, enter, step) == vector<int>({0,0,1,2}));
    assert(bfs.find(line, 0, 2, 5, 8, enter, step, false).empty());
    assert(bfs.find(line, 0, 2, 5, 7, enter, step).empty());
    assert(bfs.find(line, 1, 1, 5, 5, enter, step).empty());
    assert(bfs.find(line, 0, 0, 5, 4, enter, step).empty());
    assert(bfs.find({}, 0, 0, 0, 0, enter, step).empty());
    assert(bfs.find(line, 0, 0, INT_MAX, INT_MAX, enter, step) == vector<int>{0});
    assert(bfs.find(line, 0, 1, INT_MAX-1, INT_MAX, enter, step).size() == 2);

    // 異なる n / 開始時刻で同じ bfs を使い続ける。辺の可否は出発時刻で引く。
    for (int rep = 0; rep < 5000; ++rep) {
        int n = 1 + pick(7), first = pick(5), end = first + pick(8), after = pick(end+3);
        int s = pick(n), g = pick(n);
        bool wait = pick(2);
        Graph adj(n);
        bool edge[7][7]{}, open[13][7]{}, pass[13][7][7]{}, dp[13][7]{};
        for (int u=0; u<n; ++u) for (int v=0; v<n; ++v) {
            edge[u][v] = u == v ? wait : pick(3) == 0;
            if (edge[u][v] || u == v) adj[u].insert(adj[u].end(), 1 + pick(2), v);
        }
        for (int t=first; t<=end; ++t) for (int u=0; u<n; ++u) {
            open[t][u] = pick(4);
            for (int v=0; v<n; ++v) pass[t][u][v] = pick(4);
        }
        dp[first][s] = open[first][s];
        for (int t=first; t<end; ++t) for (int v=0; v<n; ++v) for (int u=0; u<n; ++u)
            if (dp[t][u] && edge[u][v] && pass[t][u][v] && open[t+1][v]) dp[t+1][v] = true;
        int goal = max(after, first);
        while (goal <= end && !dp[goal][g]) ++goal;
        auto p = bfs.find(adj, s, g, first, end, [&](int v,int t){return open[t][v];},
                          [&](int u,int v,int t){return pass[t][u][v];}, wait, after);
        assert(p.empty() == (goal > end));
        if (p.empty()) continue;
        assert(int(p.size()) == goal-first+1 && p.front()==s && p.back()==g);
        for (int t=first; t<=goal; ++t) {
            int v=p[t-first];
            assert(open[t][v]);
            if (t>first) {
                int u=p[t-first-1];
                assert(edge[u][v] && pass[t-1][u][v]);
            }
        }
    }
}

void reservations() {
    PathReservations r(3, 5);
    assert(r.reserve(1, {1, 0}, false));
    assert(!r.reserve(1, {0, 1}, false));  // すれ違い
    assert(!r.reserve(0, {0}));           // 後から他の人が来る
    assert(r.free(0, 0) && r.goal_from(0)==3);
    assert(!r.reserve(5, {0,1}) && !r.reserve(6,{1}) && !r.reserve(0,{}));
    assert(!r.reserve(-1, {0}) && !r.reserve(2,{2,3}) && r.free(2,2));
    Graph line{{1},{0,2},{1}};
    SpaceTimeBfs bfs;
    auto p = bfs.find(line, 0, 0, 0, 5,
        [&](int v,int t){return r.free(v,t);},
        [&](int u,int v,int t){return r.no_swap(u,v,t);}, true, r.goal_from(0));
    assert(p.empty());  // t=1 は出口が塞がり、次は逆走しかない
    PathReservations a(3, 5);
    assert(a.reserve(2,{0},false));
    p = bfs.find(line,0,0,0,5,[&](int v,int t){return a.free(v,t);},
        [&](int u,int v,int t){return a.no_swap(u,v,t);},true,a.goal_from(0));
    assert(p.size()==4 && p[2]!=0 && a.reserve(0,p) && !a.free(0,5));

    for (int rep=0; rep<500; ++rep) {
        constexpr int n=5, T=7;
        PathReservations book(n,T);
        vector<array<int,T+1>> plans;
        for (int q=0;q<25;++q) {
            int first=pick(T+1), len=1+pick(T+1-first);
            vector<int> path(len);
            for (int& v:path) v=pick(n);
            bool stay=pick(2);
            array<int,T+1> b;
            b.fill(-1);
            for (int t=first;t<=T;++t)
                if (stay || t-first<len) b[t]=path[min(t-first,len-1)];
            bool ok=true;
            for (const auto& old:plans) for (int t=first;t<=T && b[t]>=0;++t) {
                if (b[t]==old[t]) ok=false;
                if (t>first && b[t]==old[t-1] && b[t-1]==old[t]) ok=false;
            }
            assert(book.reserve(first,path,stay)==ok);
            if (ok) plans.push_back(b);
            for (int u=0;u<n;++u) {
                int earliest=0;
                for (int t=0;t<=T;++t) {
                    bool empty=true;
                    for (const auto& old:plans) if (old[t]==u) empty=false;
                    assert(book.free(u,t)==empty);
                    if (!empty) earliest=t+1;
                    if (t==T) break;
                    for (int v=0;v<n;++v) if (u!=v) {
                        bool swapped=false;
                        for (const auto& old:plans) if (old[t]==v && old[t+1]==u) swapped=true;
                        assert(book.no_swap(u,v,t)!=swapped);
                    }
                }
                assert(book.goal_from(u)==earliest);
            }
        }
    }
}

void grids() {
    using Row=uint64_t;
    for (int w: {1,2,7,31,63,64}) for (int rep=0;rep<50;++rep) {
        int h=1+pick(15);
        GridFlood64 flood(h,w);
        Graph adj(h*w);
        auto connect=[&](int a,int b){adj[a].push_back(b);adj[b].push_back(a);};
        for (int i=0;i<h*w;++i) {
            int r=i/w,c=i%w;
            if (c+1<w) {
                if (pick(4)) connect(i,i+1);
                else flood.block_right(r,c);
            }
            if (r+1<h) {
                if (pick(4)) connect(i,i+w);
                else flood.block_down(r,c);
            }
        }
        for (int trial=0;trial<10;++trial) {
            vector<Row> open(h,~Row{0}), seeds(h,0), ref(h,0);
            queue<int> q;
            vector<int> d(h*w,-1);
            for (int i=0;i<h*w;++i) {
                Row bit=Row{1}<<(i%w);
                if (!pick(6)) open[i/w]^=bit;
                if (trial && (i==w-1 || !pick(60))) seeds[i/w]|=bit;
                if (open[i/w]&seeds[i/w]&bit) q.push(i), d[i]=0;
            }
            int k=trial%2 ? INT_MAX : pick(8);
            while (!q.empty()) {
                int i=q.front(); q.pop();
                ref[i/w] |= Row{1}<<(i%w);
                if (d[i]==k) continue;
                for (int j:adj[i]) if (d[j]<0 && (open[j/w]>>(j%w)&1))
                    q.push(j), d[j]=d[i]+1;
            }
            assert(flood.run(open,seeds,k)==ref);
        }
    }
}

void exchange() {
    using Edge=pair<int,int>;
    int total=0;
    auto check=[&](int n, const vector<Edge>& edges) {
        Lowlink g(n,edges);
        for (int e=0;e<int(edges.size());++e) for (int a=0;a<n;++a) for (int b=0;b<n;++b) {
            bool reach[8][8]{};
            for (int i=0;i<n;++i) reach[i][i]=true;
            for (int i=0;i<int(edges.size());++i) {
                auto [u,v]=i==e ? Edge{a,b}:edges[i];
                reach[u][v]=reach[v][u]=true;
            }
            for (int k=0;k<n;++k) for (int i=0;i<n;++i) for (int j=0;j<n;++j)
                reach[i][j] |= reach[i][k] && reach[k][j];
            bool ok=all_of(reach[0],reach[0]+n,[](bool x){return x;});
            assert(g.connected_after_exchange(e,a,b)==ok);
            ++total;
        }
    };
    // 3 頂点の各無向辺（自己ループ込み）が 0,1,2 本の全組合せ。
    for (int code=0; code<729; ++code) {
        vector<Edge> edges;
        int v=code;
        for (int a=0;a<3;++a) for (int b=0;b<=a;++b,v/=3)
            edges.insert(edges.end(),v%3,{a,b});
        check(3,edges);
    }
    for (int rep=0;rep<1200;++rep) {
        int n=1+pick(8);
        vector<Edge> edges(1+pick(13));
        for (auto& [u,v]:edges) u=pick(n), v=pick(n);
        check(n,edges);
    }
    vector<Edge> path;
    for (int i=1;i<200000;++i) path.emplace_back(i-1,i);
    Lowlink line(200000,path);
    assert(line.connected_after_exchange(99999,0,199999));
    assert(!line.connected_after_exchange(99999,0,99999));
    cout<<"edge exchanges="<<total<<'\n';
}
}  // namespace

int main() {
    time_paths();
    reservations();
    grids();
    exchange();
    std::cout<<"PASS paths=5000 reservations=12500 grids=3000 deep=200000\n";
}
