// g++ -std=gnu++23 -O2 -DNDEBUG tests/bench_ordered_routes.cpp -o bench
// 同じ合成入力で各ケースの最小値を照合後、実行順を交互にして計測。
#include "../library/route-window-dp.hpp"
#include "../library/route-merge-dp.hpp"
#include "../library/ordered-pair-insertion.hpp"
#include <stdexcept>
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

using Costs = vector<long long>;
struct Table {
    int n;
    vector<int> w;
    int operator()(int u,int v) const { return w[u*n+v]; }
};

vector<Table> make_input(int count,int n) {
    mt19937 rng(783+n);
    vector<Table> input(count, Table{n,vector<int>(n*n)});
    for (auto& t:input) for (int& d:t.w) d=int(rng()%101)-40;
    return input;
}

// 比較元は先行条件を満たす訪問だけをたどり、共通部分の和を引き継ぐ DFS。
void precedence(int k,int pairs,int count) {
    vector<int> x(k+2);
    iota(x.begin(),x.end(),0);
    vector<Pair> before;
    vector<unsigned> need(k);
    for (int i=0;i<pairs;++i) {
        before.emplace_back(i+1,k-i);
        need[k-1-i]=1u<<i;
    }
    auto input=make_input(count,k+2);
    auto ref=[&](Costs& out) {
        out.clear();
        for (const auto& cost:input) {
            long long best=numeric_limits<long long>::max();
            auto dfs=[&](auto&& self,int u,unsigned rest,long long sum) -> void {
                if (!rest) {
                    best=min(best,sum+cost(u,k+1));
                    return;
                }
                for (unsigned s=rest;s;s&=s-1) {
                    int j=countr_zero(s);
                    if (!(need[j]&rest)) self(self,j+1,rest^(s&-s),sum+cost(u,j+1));
                }
            };
            dfs(dfs,0,(1u<<k)-1,0);
            out.push_back(best);
        }
    };
    RouteWindowDP dp;
    auto solve=[&](Costs& out) {
        out.clear();
        for (const auto& cost:input)
            out.push_back(dp.solve_before(x,0,k+1,before,cost).value().cost);
    };
    compare("window_"+to_string(k)+"_pairs"+to_string(pairs),1,ref,solve);
}

// 2 列の全合流、内側の先行制約に置き換えた部分集合 DP、2 点専用挿入と比べる。
void merge_case(int n,int m,int count,string mode) {
    int goal=n+m+1;
    vector<int> x(goal+1);
    iota(x.begin(),x.end(),0);
    vector<int> a(x.begin()+1,x.begin()+1+n), b(x.begin()+1+n,x.end()-1);
    vector<Pair> before;
    for (int i=1;i<goal-1;++i) if (i!=n) before.emplace_back(i,i+1);
    auto input=make_input(count,goal+1);
    RouteMergeDP merge;
    auto solve=[&](Costs& out) {
        out.clear();
        for (const auto& cost:input)
            out.push_back(merge.solve(0,a,b,goal,cost).value().cost);
    };
    auto label=mode+"_"+to_string(n)+"x"+to_string(m);
    if (mode=="window") {
        RouteWindowDP dp;
        compare(label,1,[&](Costs& out) {
            out.clear();
            for (const auto& cost:input)
                out.push_back(dp.solve_before(x,0,goal,before,cost).value().cost);
        },solve);
    } else if (mode=="insert") {
        auto route=a;
        route.insert(route.begin(),0);
        route.push_back(goal);
        Costs original;
        for (const auto& cost:input) {
            long long total=0;
            for (int i=0;i<=n;++i) total+=cost(route[i],route[i+1]);
            original.push_back(total);
        }
        // 従来の 2 点挿入は現在の経路費用が既知の想定。行列は参照で渡す。
        auto pair_insert=[&](Costs& out) {
            out.clear();
            for (const auto& cost:input) {
                auto r=best_ordered_pair_insertion(route,b[0],b[1],[&](int u,int v){return cost(u,v);});
                out.push_back(original[out.size()]+r.delta);
            }
        };
        compare(label,1,pair_insert,solve);
    } else {
        compare(label,1,[&](Costs& out) {
            out.clear();
            for (const auto& cost:input) {
                long long best=numeric_limits<long long>::max();
                auto dfs=[&](auto&& self,int u,int i,int j,long long sum) -> void {
                    if (i==n && j==m) best=min(best,sum+cost(u,goal));
                    if (i<n) self(self,a[i],i+1,j,sum+cost(u,a[i]));
                    if (j<m) self(self,b[j],i,j+1,sum+cost(u,b[j]));
                };
                dfs(dfs,0,0,0,0);
                out.push_back(best);
            }
        },solve);
    }
}
}

int main() {
    for (auto [k,p,cases]:vector<tuple<int,int,int>>{
             {5,1,6000},{6,1,3000},{7,1,1300},{8,1,200},{8,4,850},{10,5,60}})
        precedence(k,p,cases);
    for (auto [n,count]:vector<Pair>{{3,15000},{5,1800},{7,900},{9,420}})
        merge_case(n,n,count,"enum");
    merge_case(4,4,4000,"window");
    merge_case(6,6,1800,"window");
    merge_case(8,8,540,"window");
    merge_case(48,2,3200,"insert");
}
