// g++ -std=gnu++23 -O2 tests/ordered_routes_test.cpp -o check && ./check
#include "../library/route-window-dp.hpp"
#include "../library/route-merge-dp.hpp"
#include "../library/ordered-pair-insertion.hpp"

#include <cassert>
#include <iostream>
#include <limits>
#include <numeric>
#include <random>

namespace {
using namespace std;
using LL = long long;
using Opt = optional<LL>;
using Before = vector<pair<int,int>>;
mt19937 rng(52917);
int pick(int n) { return int(rng()%n); }

struct Graph {
    vector<vector<Opt>> w;
    Graph(int n,int t): w(n, vector<Opt>(n)) {
        for (auto& row:w) for (auto& d:row)
            if (t%2 || pick(4)) d=t%11 ? pick(41)-20 : 0;
    }
    Opt operator()(int u,int v) const { return w[u][v]; }
    Opt sum(const vector<int>& x,int l,int r) const {
        LL d=0;
        for (int i=l;i<r;++i) {
            auto e=w[x[i]][x[i+1]];
            if (!e) return nullopt;
            d+=*e;
        }
        return d;
    }
};

void bounds() {
    RouteWindowDP dp;
    auto one=[](int,int) {return 1;};
    vector<int> x{1,0,4,4,2,3};
    // 同一 ID の 2 回の訪問を逆順にする。区間外と両端をまたぐ制約も含む。
    auto r=dp.solve_before(x,1,4,{{3,2},{3,2},{1,3},{2,4},{0,2},{3,5}},one);
    assert(r && r->cost==3 && r->positions==vector<int>({3,2}));
    assert(r->order==vector<int>({4,4}));
    for (Before bad:vector<Before>{{{2,2}},{{0,0}},{{2,3},{3,2}},{{2,1}},{{4,3}},{{5,0}},{{5,3}}})
        assert(!dp.solve_before(x,1,4,bad,one));
    assert(!dp.solve_before(x,0,5,{{1,3},{3,2},{2,1}},one));
    assert(!dp.solve_before(x,2,2,{{4,1}},one));
    assert(!dp.solve_before(x,2,3,{{3,2}},one));
    assert(dp.solve_before(x,2,2,{{2,3}},one)->cost==0);
    assert(dp.solve_before(x,2,3,{{2,3}},one)->cost==1);
    auto none=[](int,int)->Opt {return nullopt;};
    assert(!dp.solve_before(x,1,4,{},none));
    assert(!dp.solve_before(x,2,3,{},none));
    for (Before bad:vector<Before>{{{-1,2}},{{2,6}},{{5,0},{5,8}}}) {
        try { dp.solve_before(x,1,4,bad,one); assert(false); } catch (const invalid_argument&) {}
    }
    x.resize(21);
    iota(x.begin(),x.end(),0);
    try { dp.solve_before(x,0,20,{},one); assert(false); } catch (const invalid_argument&) {}
    Before chain;
    for (int i=18;i>=2;--i) chain.emplace_back(i,i-1);
    auto last=dp.solve_before(x,0,19,chain,one);
    assert(last && last->cost==19);
    for (int i=0;i<18;++i) assert(last->positions[i]==18-i);
}

// 同じ地点が複数回登場する経路を繰り返し修復。訪問の同一性を別配列で追跡する。
void repeated() {
    RouteWindowDP dp;
    const int n=26;
    vector<int> x(n), task(n);
    for (int& v:x) v=pick(10);
    iota(task.begin(),task.end(),0);
    Before original;
    for (int i=1;i<n-1;i+=2) original.emplace_back(i,i+1);
    auto before=original;
    auto cost=[](int u,int v) {return (u-v)*(u-v)+u;};
    for (int rep=0;rep<500;++rep) {
        int l=pick(n-9), r=l+9;
        auto ans=dp.solve_before(x,l,r,before,cost);
        assert(ans);  // 元の順序は常に実行可能
        vector<int> pos(n),next=task;
        iota(pos.begin(),pos.end(),0);
        for (int t=0;t<r-l-1;++t) {
            pos[ans->positions[t]]=l+1+t;
            next[l+1+t]=task[ans->positions[t]];
        }
        for (auto& [a,b]:before) {
            a=pos[a];
            b=pos[b];
        }
        ans->apply(x);
        task=next;
        for (int j=0;j<int(before.size());++j) {
            auto [a,b]=before[j];
            assert(a<b && task[a]==original[j].first && task[b]==original[j].second);
        }
    }
    cout<<"successive_repairs=500 pairs=12\n";
}

void windows() {
    RouteWindowDP dp;
    int feasible=0, full=0, unconstrained=0, changed=0;
    for (int t=0;t<1800;++t) {
        int k=t%9, l=pick(3), r=l+1+k, n=r+1+pick(3);
        Graph g(n,t);
        vector<int> x(n),ids(n);
        iota(ids.begin(),ids.end(),0);
        for (int& v:x) v=pick(n);
        Before before;
        // まず実現可能な順番を 1 個作る。逆向きや自己参照の制約も別に混ぜる。
        auto plan=ids;
        shuffle(plan.begin()+l+1,plan.begin()+r,rng);
        if (t%7) {
            for (int p=0;p<k+1;++p) {
                int i=pick(n),j=pick(n);
                if (i!=j) before.emplace_back(plan[min(i,j)],plan[max(i,j)]);
            }
            if (k>=2) before.emplace_back(plan[l+1],plan[r-1]);
            if (t%4==0) before.emplace_back(pick(n),pick(n));
        }
        // 元の位置の全順列を試し、各制約を完成後の位置で直接検査する。
        vector<int> pos(n),y(n);
        auto evaluate=[&](const vector<int>& perm)->Opt {
            for (int i=0;i<n;++i) {
                pos[perm[i]]=i;
                y[i]=x[perm[i]];
            }
            for (auto [a,b]:before) if (pos[a]>=pos[b]) return nullopt;
            return g.sum(y,l,r);
        };
        Opt ref;
        do {
            auto cost=evaluate(ids);
            if (cost && (!ref || *cost<*ref)) ref=cost;
        } while (next_permutation(ids.begin()+l+1,ids.begin()+r));
        auto ans=dp.solve_before(x,l,r,before,g);
        assert(bool(ans)==bool(ref));
        if (before.empty()) {
            ++unconstrained;
            auto old=dp.solve(x,l,r,g);
            assert(bool(old)==bool(ans));
            if (old) assert(old->cost==ans->cost && old->order==ans->order);
        }
        if (!ans) continue;
        ++feasible;
        assert(ans->cost==*ref && ans->positions.size()==size_t(k));
        assert(ans->positions==dp.solve_before(x,l,r,before,g)->positions);
        auto seq=ids;
        copy(ans->positions.begin(),ans->positions.end(),seq.begin()+l+1);
        assert(is_permutation(ids.begin(),ids.end(),seq.begin()));
        if (seq!=ids) ++changed;
        assert(evaluate(seq)==ref);
        auto out=x;
        ans->apply(out);
        assert(out==y);
        if (t%2) {
            assert(*g.sum(out,0,n-1)==*g.sum(x,0,n-1)-*g.sum(x,l,r)+*ref);
            ++full;
        }
    }
    assert(full && changed && unconstrained);
    cout<<"windows=1800 feasible="<<feasible<<" reordered="<<changed<<" full="<<full
        <<" old_api="<<unconstrained<<" max_k=18\n";
}

void merges() {
    RouteMergeDP dp;
    RouteWindowDP subset;
    auto none=[](int,int)->Opt {return nullopt;};
    assert(!dp.solve(0,{}, {},0,none));
    assert(!dp.solve(0,{2},{3},1,none));
    auto blocked=[](int u,int v)->Opt {
        if (u==1 && v==2) return nullopt;
        return 1;
    };
    assert(!dp.solve(0,{1,2},{},3,blocked));
    assert(dp.solve(0,{1,2},{4},3,blocked)->source=="ABA");
    for (LL w:{numeric_limits<LL>::min(),numeric_limits<LL>::max()}) {
        auto cost=[&](int u,int)->LL {return u==0 ? w : 0;};
        assert(dp.solve(0,{1},{2},3,cost)->cost==w);
        assert(dp.solve(0,{},{},0,cost)->cost==w);
    }
    int feasible=0, both=0, pair=0, empty=0;
    for (int t=0;t<3600;++t) {
        int n=pick(7),m=pick(7);
        Graph g(9,t);
        vector<int> a(n),b(m);
        for (int& x:a) x=pick(9);
        for (int& x:b) x=pick(9);
        int start=pick(9), goal=pick(9);
        if (!n || !m) ++empty;
        auto restore=[&](const string& source) {
            vector<int> x{start};
            int i=0,j=0;
            for (char c:source) {
                assert(c=='A' || c=='B');
                x.push_back(c=='A' ? a.at(i++) : b.at(j++));
            }
            assert(i==n && j==m);
            x.push_back(goal);
            return x;
        };
        // 全ての挟み方を列挙して、完成した経路を最初から採点する。
        string pattern=string(n,'A')+string(m,'B');
        Opt ref;
        do {
            auto x=restore(pattern);
            auto cost=g.sum(x,0,n+m+1);
            if (cost && (!ref || *cost<*ref)) ref=cost;
        } while (next_permutation(pattern.begin(),pattern.end()));
        auto ans=dp.solve(start,a,b,goal,g);
        assert(bool(ans)==bool(ref));
        if (ans) {
            ++feasible;
            auto x=restore(ans->source);
            assert(vector<int>(x.begin()+1,x.end()-1)==ans->order);
            assert(ans->cost==*ref && g.sum(x,0,n+m+1)==ref);
            assert(ans->source==dp.solve(start,a,b,goal,g)->source);
        }
        if (t%4==0 || t%7==0) {
            ++both;
            Before chain;
            for (int i=1;i<n+m;++i) if (i!=n) chain.emplace_back(i,i+1);
            auto r=subset.solve_before(restore(pattern),0,n+m+1,chain,g);
            assert(bool(r)==bool(ref));
            if (r) assert(r->cost==*ref);
        }
        if (m==2 && t%2) {
            ++pair;
            auto x=a;
            x.insert(x.begin(),start);
            x.push_back(goal);
            auto p=best_ordered_pair_insertion(x,b[0],b[1],[&](int u,int v){return *g(u,v);});
            assert(*g.sum(x,0,n+1)+p.delta==*ref);
        }
    }
    assert(pair && both && empty);
    vector<int> line(20000);
    iota(line.begin(),line.end(),1);
    auto dist=[](int u,int v){return u<v ? v-u : u-v;};
    auto long_route=dp.solve(0,line,{8,18},20001,dist);
    assert(long_route && long_route->cost==20001 && long_route->order.size()==20002);
    cout<<"merges=3600 feasible="<<feasible<<" empty_side="<<empty<<" vs_subset="<<both
        <<" vs_pair="<<pair<<" long=20000+2\n";
}
}

int main() {
    bounds();
    windows();
    merges();
    repeated();
}
