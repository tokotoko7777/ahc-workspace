// g++ -std=gnu++23 -O2 -DNDEBUG tests/bench_path_search.cpp -o bench
// 同一入力で 1 回慣らし、順序を入れ替えて 8 回ずつ計測。出力・仕事量も比較する。
#include "../library/space-time-bfs.hpp"
#include "../library/grid-flood64.hpp"
#include "../library/lowlink.hpp"
#include "../library/dsu.hpp"
#include "../library/simple-beam-search.hpp"
#include "../library/tree-beam-search.hpp"
#include <array>
#include <bit>
#include <chrono>
#include <iostream>
#include <random>

namespace {
using namespace std;
using U = uint64_t;
struct Result {
    U work=0, sum=0;
    void add(U v) { sum=sum*1000003+v; }
    bool operator==(const Result&) const=default;
};
template<class F>
void measure(const char* name,F f) {
    using Clock=chrono::steady_clock;
    auto expected=f(false);
    if (!(f(true)==expected)) throw logic_error(name);
    array<double,8> ref{}, opt{};
    for (int i=0;i<8;++i) for (int j=0;j<2;++j) {
        bool fast=(i+j)%2;
        const auto start=Clock::now();
        const auto r=f(fast);
        (fast ? opt : ref)[i]=chrono::duration<double,milli>(Clock::now()-start).count();
        if (!(r==expected)) throw logic_error(name);
    }
    auto median=[](auto v){sort(v.begin(),v.end());return (v[3]+v[4])/2;};
    cout<<name<<" work="<<expected.work<<" digest="<<expected.sum
        <<" ref_ms="<<median(ref)<<" opt_ms="<<median(opt)
        <<" ratio="<<median(ref)/median(opt)<<'\n';
}

vector<vector<int>> board(int n) {
    vector<vector<int>> g(n*n);
    for (int i=0;i<n*n;++i) {
        if (i%n>0) g[i].push_back(i-1);
        if (i%n+1<n) g[i].push_back(i+1);
        if (i>=n) g[i].push_back(i-n);
        if (i+n<n*n) g[i].push_back(i+n);
    }
    return g;
}

void paths() {
    auto g=board(32);
    measure("time_reuse",[&](bool reuse) {
        SpaceTimeBfs bfs;
        Result r;
        for (int i=0;i<800;++i) {
            int s=(i*117)%1024, goal=32*((s/32+5)%32)+(s%32+4)%32;
            auto enter=[&](int v,int t){++r.work;return (v*17+t)%83!=0;};
            auto edge=[](int,int,int){return true;};
            auto p=reuse ? bfs.find(g,s,goal,3,19,enter,edge)
                         : SpaceTimeBfs{}.find(g,s,goal,3,19,enter,edge);
            r.add(p.size());
            for (int v:p) r.add(v);
        }
        return r;
    });
    vector<vector<int>> agents(32,vector<int>(65));
    for (int i=0;i<32;++i) for (int t=0;t<=64;++t) agents[i][t]=32*i+min(t%62,62-t%62);
    measure("reservations",[&](bool table){
        Result r;
        optional<PathReservations> book;
        if (table) {
            book.emplace(1024,64);
            for (auto& a:agents) if (!book->reserve(0,a)) throw logic_error("reserve");
        }
        for (int i=0;i<300000;++i) {
            int u=i*793%1024, v=u^(i%2?1:32), t=(i*371/29)%64;
            bool ok=true;
            if (table) ok=book->free(v,t+1) && book->no_swap(u,v,t);
            else for (auto& a:agents) if (a[t+1]==v || (a[t]==v && a[t+1]==u)) {
                ok=false; break;
            }
            r.add(ok);
            ++r.work;
        }
        return r;
    });
}

void flood(int k) {
    constexpr int n=32;
    auto adj=board(n);
    vector<vector<U>> masks(1200,vector<U>(n));
    mt19937 gen(53);
    for (auto& a:masks) for (auto& x:a) x=gen()|gen();
    measure(k==1 ? "grid_1" : "grid_20",[&](bool bit) {
        Result r;
        GridFlood64 f(n,n);
        vector<U> seen(n), seeds(n);
        int q[n*n];
        constexpr int s=16*n+16;
        seeds[16]=1u<<16;
        for (auto& mask:masks) {
            if (bit) {
                for (U x:f.run(mask,seeds,k)) r.add(x), r.work+=popcount(x);
            } else {
                fill(seen.begin(),seen.end(),0);
                int left=0,right=0;
                if (mask[16]&seeds[16]) seen[16]=seeds[16],q[right++]=s;
                for (int d=0;d<k && left<right;++d) {
                    int end=right;
                    while (left<end) for (int j:adj[q[left++]]) {
                        U b=U{1}<<(j%n);
                        if (b&mask[j/n]&~seen[j/n]) q[right++]=j,seen[j/n]|=b;
                    }
                }
                for (U x:seen) r.add(x), r.work+=popcount(x);
            }
        }
        return r;
    });
}

void exchange(int attempts) {
    vector<pair<int,int>> edges;
    for (int i=1;i<200;++i) edges.emplace_back(i-1,i);
    for (int i=0;i<195;i+=5) edges.emplace_back(i,i+3);
    measure(attempts==1 ? "swap_1" : "swap_200",[&](bool fast) {
        Result r;
        for (int round=0;round<(attempts==1?800:100);++round) {
            optional<Lowlink> g;
            if (fast) g.emplace(200,edges);
            for (int j=0;j<attempts;++j) {
                int e=(j*71+round)%edges.size(),a=(j+round)%200,b=(j*13+round)%200;
                if (fast) r.add(g->connected_after_exchange(e,a,b));
                else {
                    Dsu d(200);
                    for (int i=0;i<int(edges.size());++i) if (i!=e)
                        d.unite(edges[i].first,edges[i].second);
                    d.unite(a,b);
                    r.add(d.components==1);
                }
                ++r.work;
            }
        }
        return r;
    });
}

template<int N>
void beams() {
    struct State {array<unsigned,N> a{}; unsigned score=0;};
    struct Move {unsigned id, old=0;};
    constexpr int width=64;
    measure(N==8 ? "beam_32B" : "beam_4096B",[](bool tree){
        Result r;
        for (unsigned rep=1;rep<=12;++rep) {
            auto moves=[](const State&){
                return array<Move,6>{{{0},{1},{2},{3},{4},{5}}};
            };
            auto apply=[&](State& s,Move& m){
                m.old=s.score;
                unsigned& cell=s.a[(s.score*97+m.id)%N];
                s.score+=1+(rep+m.id*31+(++cell)*7+s.score*19)%79;
            };
            auto undo=[](State& s,Move m){
                s.score=m.old;
                --s.a[(s.score*97+m.id)%N];
            };
            auto rank=[](const State& s){return s.score;};
            if (tree) {
                TreeBeamSearch<State,Move,unsigned> b({},0,width);
                b.reserve_candidates(width*6);
                for (int i=0;i<32;++i) {
                    b.step(moves,apply,undo,rank);
                    r.work+=b.last_generated_count();
                    r.add(b.best_score());
                }
            } else {
                SimpleBeamSearch<State,unsigned> b({},width);
                b.reserve_candidates(width*6);
                for (int i=0;i<32;++i) {
                    b.step_each([&](const State& s,auto emit){
                        for (auto m:moves(s)) {
                            auto child=s;
                            apply(child,m);
                            emit(std::move(child));
                        }
                    },rank);
                    r.work+=b.last_generated_count();
                    r.add(b.best().score);
                }
            }
        }
        return r;
    });
}
}  // namespace
int main(){
    paths();
    flood(1);
    flood(20);
    exchange(1);
    exchange(200);
    beams<8>();
    beams<1024>();
}
