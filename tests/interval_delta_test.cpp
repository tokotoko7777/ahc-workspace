// GNU C++23. 全辺再計算・時刻別 DP・第一陣の BFS と独立に照合する。
#include "../library/edge-batch-delta.hpp"
#include "../library/edge-swap-delta.hpp"
#include "../library/safe-interval-path.hpp"
#include "../library/space-time-bfs.hpp"
#include <array>
#include <climits>
#include <iostream>
#include <random>

namespace {
using namespace std;
using Pair = pair<int,int>;
using Graph = vector<vector<int>>;
mt19937 rng(20261223);
int pick(int n) { return int(rng()%n); }

void deltas() {
    auto cost=[](int i,int a,int b) -> long long {
        return 1LL*(i+1)*(5*a-3*b+a*b)*1000003;
    };
    long long count=0;
    auto run=[&](int n,const vector<Pair>& edges,int trials) {
        const EdgeBatchDelta batch(n,edges);
        EdgeSwapDelta swapper(n,edges);
        vector<int> x(n);
        for (int& v:x) v=pick(13)-6;
        auto full=[&](const vector<int>& z){
            long long sum=0;
            for (int i=0;i<int(edges.size());++i) {
                auto [u,v]=edges[i];
                sum+=cost(i,z[u],z[v]);
            }
            return sum;
        };
        for (int rep=0;rep<trials;++rep) {
            int a=pick(n), b=pick(n);
            vector<Pair> edit;
            if (rep%4==0) edit={{a,x[b]},{b,x[a]}};
            if (rep%4==1) edit={{a,x[a]+1},{a,x[a]}};
            if (rep%4==2) for (int i=0;i<n;++i) edit.emplace_back(i,pick(11)-5);
            if (rep%4==3) for (int k=pick(2*n+1);k;--k) edit.emplace_back(pick(n),pick(19)-9);
            auto before=x, y=x;
            vector<int> touched(n), calls(edges.size());
            for (auto [v,val]:edit) y[v]=val, touched[v]=1;
            auto d=batch.delta(x,edit,[&](int id,int u,int v) {
                ++calls[id];
                return cost(id,u,v);
            });
            for (int i=0;i<int(edges.size());++i) {
                auto [u,v]=edges[i];
                assert(calls[i]==2*(touched[u]||touched[v]));
            }
            assert(x==before && d==full(y)-full(x));
            if (rep%4==0) assert(d==swapper.delta(x,a,b,cost));
            if (pick(2)) {
                batch.apply(x,edit);
                assert(x==y);
            }
            ++count;
        }
    };
    run(1,{},100);
    run(3,{{1,1},{1,2},{2,1},{1,2},{2,2}},100);
    for (int rep=0;rep<600;++rep) {
        int n=1+pick(20);
        vector<Pair> edges(pick(70));
        for (auto& [u,v]:edges) u=pick(n),v=pick(n);
        run(n,edges,64);
    }
    cout<<"edge_batch="<<count<<'\n';
}

struct Board {
    int n, T;
    Graph g;
    SafeIntervalPath p;
    vector<vector<bool>> free;
    vector<vector<vector<bool>>> pass;
    Board(int n,int T):n(n),T(T),g(n),p(n,T),free(T+1,vector<bool>(n,true)),
        pass(T,vector<vector<bool>>(n,vector<bool>(n,true))) {}
    void close(int v,int a,int b) {
        p.block_vertex(v,a,b);
        for (int t=a;t<=b;++t) free[t][v]=false;
    }
    void ban(int u,int v,int a,int b) {
        p.block_edge(u,v,a,b);
        for (int t=a;t<=b;++t) pass[t][u][v]=false;
    }
    int after(int v) const {
        for (int t=T;t>=0;--t) if (!free[t][v]) return t+1;
        return 0;
    }
    int reference(int s,int goal,int t0,int limit,int earliest) const {
        vector<bool> reach(n);
        reach[s]=free[t0][s];
        for (int t=t0;t<=limit;++t) {
            if (reach[goal] && t>=earliest) return t;
            if (t==limit) break;
            auto next=reach;  // その場で 1 手待つ
            for (int u=0;u<n;++u) if (reach[u])
                for (int v:g[u]) if (pass[t][u][v]) next[v]=true;
            for (int v=0;v<n;++v) reach[v]=next[v] && free[t+1][v];
        }
        return -1;
    }
    void check(int s,int goal,int t0,int limit,int earliest) {
        assert(p.goal_from(goal)==after(goal));
        int answer=reference(s,goal,t0,limit,earliest);
        SpaceTimeBfs bfs;
        auto ref=bfs.find(g,s,goal,t0,limit,[&](int v,int t){return free[t][v];},
            [&](int u,int v,int t){return pass[t][u][v];},true,earliest);
        auto path=p.find(g,s,goal,t0,limit,earliest);
        assert((ref.empty() ? -1 : t0+int(ref.size())-1)==answer);
        assert((path.empty() ? -1 : path.back().last)==answer);
        if (answer<0) return;
        int time=t0;
        for (auto x:path) {
            assert(x.first==time && x.first<=x.last);
            time=x.last+1;
        }
        auto route=p.expand(path);
        assert(route.size()==ref.size() && route.front()==s && route.back()==goal);
        for (int t=t0;t<=answer;++t) {
            int v=route[t-t0];
            assert(free[t][v]);
            if (t==t0) continue;
            int u=route[t-t0-1];
            assert(pass[t-1][u][v]);
            assert(u==v || find(g[u].begin(),g[u].end(),v)!=g[u].end());
        }
    }
};

void intervals() {
    int cases=0;
    // 2 頂点 3 時刻の頂点閉鎖 6 ビットと有向辺閉鎖 4 ビットを全探索。
    for (int mask=0;mask<1024;++mask) {
        Board b(2,2);
        b.g={{1},{0}};
        for (int t=0;t<=2;++t) for (int v=0;v<2;++v) {
            if ((mask>>(2*t+v))&1) b.close(v,t,t);
            if (t<2 && ((mask>>(6+2*t+v))&1)) b.ban(v,1-v,t,t);
        }
        for (int s=0;s<2;++s) for (int v=0;v<2;++v) for (int a=0;a<=3;++a)
            b.check(s,v,0,2,a), ++cases;
    }
    for (int rep=0;rep<2000;++rep) {
        int n=1+pick(9), T=pick(19);
        Board b(n,T);
        for (int i=0;i<n*n;++i) if (!pick(3)) b.g[pick(n)].push_back(pick(n));
        for (int q=0;q<12;++q) {
            if (q%4==0) for (int k=pick(n*3+1);k;--k) {
                int u=pick(n),v=pick(n);
                if (T && u!=v && pick(2)) {
                    int a=pick(T);
                    b.ban(u,v,a,a+pick(T-a));
                } else {
                    int a=pick(T+1);
                    b.close(v,a,a+pick(T-a+1));
                }
            }
            int s=pick(n),v=pick(n),t0=pick(T+1);
            b.check(s,v,t0,t0+pick(T-t0+1),q%2 ? b.after(v) : pick(T+2));
            ++cases;
        }
    }
    cout<<"interval_search="<<cases<<'\n';
}

void bookings() {
    // 同じ順で計画する。窓の追加後の再探索、居残り、到着後の消滅、逆走を含む。
    int accepted=0;
    for (int i=0;i<500;++i) {
        constexpr int n=7,T=13;
        Graph g(n);
        for (int v=0;v<n;++v) g[v]={(v+n-1)%n,(v+1)%n};
        PathReservations r(n,T);
        SafeIntervalPath p(n,T);
        SpaceTimeBfs bfs;
        for (int j=0;j<15;++j) {
            int s=pick(n),v=pick(n),t=pick(T+1);
            bool stay=pick(2);
            assert(p.goal_from(v)==r.goal_from(v));
            auto path=p.find(g,s,v,t,T,stay ? p.goal_from(v):0);
            auto ref=bfs.find(g,s,v,t,T,[&](int a,int b){return r.free(a,b);},
                [&](int a,int b,int c){return r.no_swap(a,b,c);},true,stay ? r.goal_from(v):0);
            auto route=p.expand(path);
            assert(route.size()==ref.size());
            if (path.empty()) continue;
            assert(r.reserve(t,route,stay));
            p.block_path(path,stay);
            ++accepted;
        }
    }
    cout<<"sequential=7500 accepted="<<accepted<<'\n';
}

void bounds() {
    Graph g{{1},{0,2},{1}};
    SafeIntervalPath p(3,INT_MAX-1);
    p.block_vertex(1,0,999999999);
    p.block_edge(0,1,1200000000,1299999999);
    p.block_edge(0,1,999999999,1199999999);
    auto a=p.find(g,0,2,1,INT_MAX-1);
    assert(a.size()==3 && a[0].last==1300000000 && a[2].last==1300000002);
    assert(p.find(g,0,2,1,1300000001).empty());
    p.block_edge(0,1,1300000000,INT_MAX-2);
    assert(p.find(g,0,2,1,INT_MAX-1).empty());
    p.block_vertex(2,INT_MAX-1,INT_MAX-1);
    assert(p.goal_from(2)==INT_MAX);
    assert(p.find(g,1,2,INT_MAX-2,INT_MAX-1).empty());
    assert(p.find(g,0,0,-1,0).empty() && p.find(g,1,1,2,1).empty());
    assert(p.find(g,0,0,INT_MAX-1,INT_MAX-1).size()==1);
    SafeIntervalPath q(3,5);
    q.block_path({{1,1,1},{0,2,2}},false);
    assert(q.find(g,0,2,0,5).empty());  // t=1 は移動不可、t=2 は逆走
    try { q.block_edge(1,1,0,1); assert(false); } catch (const invalid_argument&) {}
    try { q.block_path({{2,0,0},{1,2,3}}); assert(false); } catch (const invalid_argument&) {}
    assert(q.goal_from(2)==0);
}
}  // namespace

int main() {
    deltas();
    intervals();
    bookings();
    bounds();
    std::cout<<"PASS\n";
}
