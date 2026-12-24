// g++ -std=gnu++23 -O2 -DNDEBUG tests/bench_interval_delta.cpp -o bench
// 合成入力のみ。両方式に同じ候補列を与え、結果を全件照合後に交互計測。
#include "../library/edge-batch-delta.hpp"
#include "../library/edge-swap-delta.hpp"
#include "../library/space-time-bfs.hpp"
#include "../library/safe-interval-path.hpp"
#include <array>
#include <chrono>
#include <iostream>
#include <numeric>
#include <random>
#include <string>

namespace {
using namespace std;
using Clock = chrono::steady_clock;
using Pair = pair<int,int>;

template<class F, class G>
void compare(const string& label, int repeats, F baseline, G candidate) {
    vector<long long> a,b;
    baseline(a);
    candidate(b);
    if (a!=b) throw logic_error(label);
    const auto expected=a;
    auto run=[&](auto f,auto& out) {
        auto start=Clock::now();
        for (int k=0;k<repeats;++k) f(out);
        const auto ms=chrono::duration<double,milli>(Clock::now()-start).count();
        if (out!=expected) throw logic_error(label);
        return ms;
    };
    array<double,8> ref{}, opt{};
    for (int i=0;i<8;++i) {
        if (i%2) opt[i]=run(candidate,b);
        ref[i]=run(baseline,a);
        if (i%2==0) opt[i]=run(candidate,b);
    }
    auto median=[](auto& times) {
        sort(times.begin(),times.end());
        return (times[3]+times[4])*0.5;
    };
    cout<<label<<" count="<<a.size()*repeats<<" checksum="<<accumulate(a.begin(),a.end(),0LL)
        <<" ref_ms="<<median(ref)<<" new_ms="<<median(opt)
        <<" ratio="<<median(ref)/median(opt)<<'\n';
}

void edges() {
    const int n=400;
    vector<Pair> edges;
    for (int v=0;v<n;++v) {
        edges.emplace_back(v,(v+20)%n);
        edges.emplace_back(v,v%20==19 ? v-19 : v+1);
    }
    EdgeSwapDelta swapper(n,edges);
    EdgeBatchDelta batch(n,edges);
    auto cost=[](int id,int a,int b) {return (a-b)*(a-b)+(id%11)*a;};
    auto full=[&](const vector<int>& x){
        long long sum=0;
        for (int i=0;i<int(edges.size());++i)
            sum+=cost(i,x[edges[i].first],x[edges[i].second]);
        return sum;
    };
    mt19937 rng(123);
    vector<int> x(n),y(n), order(n);
    iota(order.begin(),order.end(),0);
    for (int& v:x) v=rng()%100;
    const auto before=full(x);
    for (int k:{2,4,8,32,48,64,128,400}) {
        vector<vector<Pair>> proposals(4096);
        for (auto& edits:proposals) {
            shuffle(order.begin(),order.end(),rng);
            for (int i=0;i<k;++i)
                edits.emplace_back(order[i],x[order[(i+1)%k]]);
        }
        auto diff=[&](auto& scores){
            scores.clear();
            for (auto& e:proposals) scores.push_back(batch.delta(x,e,cost));
        };
        compare("edge_full_"+to_string(k),1,[&](auto& scores) {
            scores.clear();
            for (auto& e:proposals) {
                y=x;
                for (auto [v,z]:e) y[v]=z;
                scores.push_back(full(y)-before);
            }
        },diff);
        if (k==2) compare("edge_swap_2",12,[&](auto& scores){
            scores.clear();
            for (auto& e:proposals)
                scores.push_back(swapper.delta(x,e[0].first,e[1].first,cost));
        },diff);
    }
}

void routes(bool dense,int gate,int queries) {
    // 10x10 格子。中間 8 行の各 2 レーンを人が往復。疎なら空き時間も長い。
    const int T=gate+24;
    vector<vector<int>> adj(100);
    for (int v=0;v<100;++v) {
        if (v%10>0) adj[v].push_back(v-1);
        if (v%10<9) adj[v].push_back(v+1);
        if (v>=10) adj[v].push_back(v-10);
        if (v<90) adj[v].push_back(v+10);
    }
    vector<SafeIntervalPath::Path> runs;
    vector<vector<int>> positions;
    for (int row=1;row<=8;++row) for (int col:{2,6}) {
        if (!dense && (row!=4 || col!=2)) continue;
        SafeIntervalPath::Path path;
        const int stride=dense ? 1 : 12;
        for (int t=0;t<=T;t+=stride)
            path.push_back({row*10+col+(t/stride)%2,t,min(t+stride-1,T)});
        runs.push_back(path);
    }
    if (gate>0) runs.push_back({{99,0,gate-1}});
    for (auto& p:runs) positions.push_back(SafeIntervalPath::expand(p));
    auto label=string(dense?"dense":"sparse")+"_gate"+to_string(gate)+"_q"+to_string(queries);
    // 予約表の構築、探索、経路の各時刻への展開を含める。入力の作成は含めない。
    int repeats=queries==1 ? 120 : (gate ? 8 : 48);
    compare(label,repeats,[&](auto& times) {
        times.clear();
        SpaceTimeBfs bfs;
        PathReservations r(100,T);
        for (auto& p:positions) if (!r.reserve(0,p,false)) throw logic_error("collision");
        for (int i=0;i<queries;++i) {
            auto path=bfs.find(adj,i%10,99,i%3,T,
                [&](int v,int t){return r.free(v,t);},
                [&](int u,int v,int t){return r.no_swap(u,v,t);});
            times.push_back(path.empty() ? -1 : i%3+int(path.size())-1);
        }
    },[&](auto& times) {
        times.clear();
        SafeIntervalPath p(100,T);
        for (auto& r:runs) p.block_path(r,false);
        for (int i=0;i<queries;++i) {
            auto path=p.expand(p.find(adj,i%10,99,i%3,T));
            times.push_back(path.empty() ? -1 : i%3+int(path.size())-1);
        }
    });
}
}  // namespace

int main() {
    edges();
    for (bool dense:{false,true})
        for (int gate:{0,16,24,32,64,128,256})
            for (int q:{1,30}) if (q==30 || gate==0 || gate==128 || gate==256) routes(dense,gate,q);
}
