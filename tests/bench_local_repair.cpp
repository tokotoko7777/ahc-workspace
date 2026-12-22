// g++ -std=gnu++23 -O2 -DNDEBUG tests/bench_local_repair.cpp -o bench
// 同じ合成入力で最小値・各試行の得点差を照合後、実行順を交互にして計測。
#include "../library/route-window-dp.hpp"
#include "../library/conflict-assignment.hpp"
#include "../library/edge-batch-delta.hpp"
#include <cmath>
#include <limits>
#include <tuple>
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

using Scores = vector<long long>;

void route(int k, int cases) {
    mt19937 rng(301+k);
    vector<int> order(k+2);
    iota(order.begin(),order.end(),0);
    vector<vector<int>> trials(cases,vector<int>((k+2)*(k+2)));
    for (auto& w: trials) for (int& d:w) d=int(rng()%101)-40;
    RouteWindowDP dp;
    // 参照は順列の共通部分を再加算しない DFS。最小値のみ求め、復元は省略。
    auto ref=[&](Scores& out) {
        out.clear();
        for (const auto& w:trials) {
            long long best=numeric_limits<long long>::max();
            auto dfs=[&](auto&& self,int u,unsigned rest,long long sum)->void {
                if (!rest) {
                    best=min(best,sum+w[u*(k+2)+k+1]);
                    return;
                }
                for (unsigned s=rest;s;s&=s-1) {
                    int v=countr_zero(s)+1;
                    self(self,v,rest^(s&-s),sum+w[u*(k+2)+v]);
                }
            };
            dfs(dfs,0,(1u<<k)-1,0);
            out.push_back(best);
        }
    };
    auto run=[&](Scores& out) {
        out.clear();
        for (const auto& w:trials) {
            auto r=dp.solve(order,0,k+1,[&](int u,int v){return w[u*(k+2)+v];});
            out.push_back(r.value().cost);
        }
    };
    compare("window_k"+to_string(k),1,ref,run);
}

void assign_case(int n,int rate,int cases) {
    mt19937 rng(802+n);
    struct Trial {
        vector<int> cost;
        vector<array<int,4>> pairs;
    };
    vector<Trial> trials(cases);
    for (auto& t:trials) {
        t.cost.resize(n*n);
        for (int& d:t.cost) d=int(rng()%101)-40;
        for (int i=0;i<n;++i) for (int j=0;j<i;++j)
            for (int a=0;a<n;++a) for (int b=0;b<n;++b)
                if (a!=b && (a!=i || b!=j) && int(rng()%rate)==0)
                    t.pairs.push_back({i,a,j,b});  // 対角の解は常に合法
    }
    // 参照も競合をビットで伝播。行順固定、未割当行の初期最小値の和で枝刈り。
    auto ref=[&](Scores& out) {
        out.clear();
        for (const auto& t:trials) {
            vector<unsigned> ban(n*n*n);
            for (auto [i,a,j,b]:t.pairs) ban[(j*n+b)*n+i]|=1u<<a;
            vector<int> lower(n+1);
            for (int i=n-1;i>=0;--i) {
                auto first=t.cost.begin()+i*n;
                lower[i]=lower[i+1]+*min_element(first,first+n);
            }
            vector<unsigned> live((n+1)*n,(1u<<n)-1);
            long long best=numeric_limits<long long>::max();
            auto dfs=[&](auto&& self,int i,long long sum)->void {
                if (sum+lower[i]>=best) return;
                if (i==n) {
                    best=sum;
                    return;
                }
                auto row=live.data()+i*n;
                for (unsigned s=row[i];s;s&=s-1) {
                    int choice=i*n+countr_zero(s);
                    for (int k=i+1;k<n;++k)
                        row[n+k]=row[k]&~((s&-s)|ban[choice*n+k]);
                    self(self,i+1,sum+t.cost[choice]);
                }
            };
            dfs(dfs,0,0);
            out.push_back(best);
        }
    };
    auto run=[&](Scores& out) {
        out.clear();
        for (const auto& t:trials) {
            ConflictAssignment a(n,n);
            for (int i=0;i<n;++i) for (int c=0;c<n;++c)
                a.allow(i,c,t.cost[i*n+c]);
            for (auto [i,c,j,d]:t.pairs) a.forbid_pair(i,c,j,d);
            auto r=a.solve();
            if (!r.complete) throw logic_error("incomplete");
            out.push_back(r.cost.value());
        }
    };
    compare("assign_n"+to_string(n)+"_p1of"+to_string(rate),1,ref,run);
}

template<class Cost>
void edits(const string& name,Cost cost) {
    mt19937 rng(730);
    constexpr int n=400;
    vector<Pair> edges;
    for (int i=0;i<n;++i) {
        edges.emplace_back(i,(i+20)%n);
        edges.emplace_back(i,i%20==19 ? i-19 : i+1);
    }
    vector<int> initial(n);
    for (int& v:initial) v=rng()%65536;
    vector<array<Pair,6>> proposals(8000);
    for (auto& change:proposals)
        for (auto& [u,val]:change) u=rng()%n, val=rng()%65536;
    EdgeBatchDelta g(n,edges);
    for (int freq : {100,2,1}) {
        // 変更列は固定。計測外で最後の配列も独立に作り、両者の総費用を検査。
        auto last=initial;
        for (int i=freq-1;i<int(proposals.size());i+=freq)
            for (auto [u,x]:proposals[i]) last[u]=x;
        auto full=[&](const vector<int>& x) {
            long long sum=0;
            for (int i=0;i<int(edges.size());++i)
                sum+=cost(i,x[edges[i].first],x[edges[i].second]);
            return sum;
        };
        auto start=full(initial), expected=full(last);
        auto run=[&]<bool cached>(Scores& out) {
            out.clear();
            auto x=initial;
            long long total=start;
            EdgeBatchDelta::Cache cache;
            if constexpr (cached) cache=g.make_cache(x,cost);
            int i=0;
            for (const auto& change:proposals) {
                if constexpr (cached) {
                    out.push_back(g.cached_delta(x,change,cost,cache));
                    if (++i%freq==0) g.apply_cached(x,change,cost,cache);
                } else {
                    out.push_back(g.delta(x,change,cost));
                    if (++i%freq==0) {
                        total+=out.back();
                        g.apply(x,change);
                    }
                }
            }
            if ((cached ? cache.total : total)!=expected || x!=last) throw logic_error("cache");
        };
        compare(name+"_"+to_string(100/freq)+"pct",2,
                [&](Scores& out){run.template operator()<false>(out);},
                [&](Scores& out){run.template operator()<true>(out);});
    }
}
}

int main() {
    for (auto [k,n]:vector<Pair>{{3,20000},{5,4000},{6,1200},{7,500},{8,80},{9,12}})
        route(k,n);
    for (auto [n,p,cases]:vector<tuple<int,int,int>>{{4,25,6000},{8,25,300},{10,25,60},{10,3,150}})
        assign_case(n,p,cases);
    edits("square",[](int,int a,int b){return 1LL*(a-b)*(a-b);});
    edits("hypot",[](int,int a,int b){
        return llround(hypot(a%256-b%256,a/256-b/256));
    });
}
