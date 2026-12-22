// g++ -std=gnu++23 -O2 tests/local_repair_test.cpp -o check && ./check
#include "../library/route-window-dp.hpp"
#include "../library/conflict-assignment.hpp"
#include "../library/edge-batch-delta.hpp"
#include "../library/hungarian.hpp"
#include "../library/route-utils.hpp"

#include <array>
#include <cassert>
#include <iostream>
#include <limits>
#include <numeric>
#include <random>

namespace {
using namespace std;
using LL = long long;
using Opt = optional<LL>;
mt19937 rng(24357);
int pick(int n) { return int(rng() % n); }

void windows() {
    RouteWindowDP dp;
    vector<int> line(21);
    iota(line.begin(), line.end(), 0);
    auto one = [](int, int) { return 1; };
    assert(dp.solve(line, 3, 3, one)->cost == 0);
    assert(dp.solve(line, 0, 19, one)->cost == 19);
    for (auto [l,r] : vector<pair<int,int>>{{-1,1},{3,1},{0,21},{0,20}}) {
        try { dp.solve(line, l, r, one); assert(false); } catch (const invalid_argument&) {}
    }
    for (LL w : {numeric_limits<LL>::max(), numeric_limits<LL>::min()}) {
        auto e = [w](int u,int) {return u ? 0LL : w;};
        assert(dp.solve(line,0,3,e)->cost == w);
    }
    auto none = [](int,int) -> Opt {return nullopt;};
    for (int i=1; i<=6; ++i) assert(!dp.solve(line,0,i,none));
    int legal = 0, repaired = 0, checked_total = 0;
    for (int t=0; t<1400; ++t) {
        int k = t%9, l = pick(4), r = l+k+1, n = r+1+pick(4);
        vector<int> route(n);
        iota(route.begin(),route.end(),0);
        shuffle(route.begin(),route.end(),rng);
        if (t%3==0) route[r]=route[l];
        if (t%5==0 && k>=2) route[l+1]=route[l+2];
        vector<vector<Opt>> w(n,vector<Opt>(n));
        for (auto& row : w) for (auto& d : row)
            if (t%2 || pick(4)) d = t%7==0 ? 0 : pick(31)-15;
        auto cost = [&](int a,int b){return w[a][b];};
        auto sum = [&](const vector<int>& x) -> Opt {
            LL total=0;
            for (int i=l;i<r;++i) {
                auto e=cost(x[i],x[i+1]);
                if (!e) return nullopt;
                total+=*e;
            }
            return total;
        };
        // 全順列で比較。区間の外と両端は一切触らない。
        auto x=route;
        auto a=x.begin()+l+1, b=x.begin()+r;
        sort(a,b);
        Opt ref;
        do {
            auto d=sum(x);
            if (d && (!ref || *d<*ref)) ref=d;
        } while (next_permutation(a,b));
        auto ans=dp.solve(route,l,r,cost);
        assert(bool(ans)==bool(ref));
        if (!ans) continue;
        ++legal;
        assert(ans->cost==*ref && ans->order.size()==size_t(k));
        assert(ans->order==dp.solve(route,l,r,cost)->order);
        auto out=route;
        ans->apply(out);
        assert(sum(out)==ref);
        if (!sum(route)) ++repaired;
        if (t%2) {
            auto dist=[&](int u,int v){return *w[u][v];};
            assert(route_length(out,dist)==route_length(route,dist)-*sum(route)+*ref);
            ++checked_total;
        }
        sort(out.begin()+l+1,out.begin()+r);
        assert(out==x);
    }
    assert(repaired>0 && checked_total==700);
    cout<<"window cases=1400 feasible="<<legal<<" fixed_infeasible="<<repaired
        <<" full_totals="<<checked_total<<" max_k=18\n";
}

void assignments() {
    ConflictAssignment big(64,64);
    for (int i=0;i<64;++i) big.allow(i,63-i,-1);
    big.forbid_pair(0,63,1,0);
    assert(big.solve().cost==-64);
    big.forbid_pair(1,62,0,63);
    assert(!big.solve().cost);
    assert(!ConflictAssignment(2,1).solve().cost);
    try { ConflictAssignment bad(1,65); assert(false); } catch (const invalid_argument&) {}
    // 先に見つかる費用 100 の解は暫定。残りの負辺を含む最適解を落とさない。
    ConflictAssignment cut(2,2);
    cut.allow(0,0,0); cut.allow(0,1,4); cut.allow(1,0,-7); cut.allow(1,1,100);
    assert(!cut.solve(0).complete && !cut.solve(0).cost);
    assert(!cut.solve(3).complete && cut.solve(3).cost==100);
    assert(cut.solve().complete && cut.solve().cost==-3);
    int impossible=0, limited=0;
    for (int t=0; t<1800; ++t) {
        int m=t%8, n=pick(m+1);
        ConflictAssignment a(n,m);
        vector<vector<Opt>> w(n,vector<Opt>(m));
        for (int i=0;i<n;++i) for (int j=0;j<m;++j) if (pick(4)) {
            w[i][j]=(t%5) ? pick(21)-10 : 0;
            a.allow(i,j,99);
            a.allow(i,j,*w[i][j]);
        }
        vector<array<int,4>> ban;
        if (n>1) for (int z=0;z<n*m;++z) {
            int i=pick(n),j=pick(n),c=pick(m),d=pick(m);
            if (i==j) continue;
            a.forbid_pair(i,c,j,d);
            ban.push_back({i,c,j,d});
        }
        auto check=[&](const vector<int>& x) -> Opt {
            assert(x.size()==size_t(n));
            vector<int> used(m);
            LL score=0;
            for (int i=0;i<n;++i) {
                assert(0<=x[i] && x[i]<m);
                assert(!used[x[i]]);
                used[x[i]]=1;
                if (!w[i][x[i]]) return nullopt;
                score+=*w[i][x[i]];
            }
            for (auto [i,c,j,d] : ban) if (x[i]==c && x[j]==d) return nullopt;
            return score;
        };
        vector<int> cols(m);
        iota(cols.begin(),cols.end(),0);
        Opt ref;
        do {
            auto cost=check(vector<int>(cols.begin(),cols.begin()+n));
            if (cost && (!ref || *cost<*ref)) ref=cost;
        } while (next_permutation(cols.begin(),cols.end()));
        const auto ans=a.solve();
        assert(ans.complete && ans.cost==ref);
        if (ans.cost) assert(check(ans.column)==ref);
        else ++impossible;
        assert(a.solve().column==ans.column);
        uint64_t cap=pick(15);
        const auto partial=a.solve(cap);
        assert(partial.nodes<=cap);
        if (partial.cost) assert(check(partial.column)==partial.cost && ref && *partial.cost>=*ref);
        if (partial.complete) assert(partial.cost==ref);
        else ++limited;
    }
    assert(impossible>0 && limited>0);
    for (int t=0;t<160;++t) {
        int n=1+t%8;
        ConflictAssignment a(n,n);
        vector<vector<LL>> w(n,vector<LL>(n));
        for (int i=0;i<n;++i) for (int j=0;j<n;++j) a.allow(i,j,w[i][j]=pick(81)-40);
        auto col=hungarian_minimum_assignment(w);
        LL cost=0;
        for (int i=0;i<n;++i) cost+=w[i][col[i]];
        assert(a.solve().cost==cost);
    }
    cout<<"assignment cases=1800 impossible="<<impossible<<" interrupted="<<limited
        <<" hungarian=160 columns=64\n";
}

void caches() {
    using Pair=pair<int,int>;
    int accepted=0;
    for (int t=0;t<300;++t) {
        int n=1+pick(15), m=pick(45);
        vector<Pair> edges(m);
        for (auto& [u,v] : edges) u=pick(n), v=pick(n);
        vector<int> x(n);
        for (int& i:x) i=pick(25)-12;
        int calls=0;
        auto cost=[&](int id,int a,int b) -> LL {
            ++calls;
            return (id+1LL)*(3*a-b)+a*b;
        };
        auto full=[&](const vector<int>& y) {
            LL z=0;
            for (int i=0;i<m;++i) z+=cost(i,y[edges[i].first],y[edges[i].second]);
            return z;
        };
        EdgeBatchDelta g(n,edges);
        auto cache=g.make_cache(x,cost);
        assert(calls==m && cache.total==full(x));
        for (int rep=0;rep<100;++rep) {
            vector<Pair> edits(pick(n+4));
            auto next=x;
            vector<int> affected(n);
            for (auto& [u,z]:edits) {
                u=pick(n);
                z=pick(51)-25;
                next[u]=z;
                affected[u]=1;
            }
            int count=0;
            for (auto [u,v] : edges) count+=affected[u] || affected[v];
            LL base=full(x), d=full(next)-base;
            const auto old=cache.edge;
            calls=0;
            assert(g.cached_delta(x,edits,cost,cache)==d && calls==count);
            assert(g.delta(x,edits,cost)==d);
            // 検討中の別案を棄却しても、先に調べた案を採用できる。
            g.cached_delta(x,vector<Pair>{{0,3}},cost,cache);
            assert(cache.edge==old && cache.total==base);
            if (pick(3)==0) {
                ++accepted;
                calls=0;
                g.apply_cached(x,edits,cost,cache);
                assert(calls==count && x==next && cache.total==base+d);
            }
            assert(cache.total==full(x));
            for (int i=0;i<m;++i)
                assert(cache.edge[i]==cost(i,x[edges[i].first],x[edges[i].second]));
        }
    }
    cout<<"cache trials=30000 accepted="<<accepted<<" full_scores_and_edge_calls=OK\n";
}
}

int main() {
    windows();
    assignments();
    caches();
}
