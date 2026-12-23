// AHC045 - Oracle-Guided Road Network Planning
// https://atcoder.jp/contests/ahc045/tasks/ahc045_a
// 既存部品を用いた練習解。公式テスターを通して標準入出力で対話する。
#include "library/hilbert-order.hpp"
#include "library/dsu.hpp"
#include "library/hungarian.hpp"
#include "library/edge-batch-delta.hpp"
#include "library/simulated-annealing.hpp"
#include "library/timer.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <numeric>
#include <random>
#include <utility>
#include <vector>
using namespace std;

using Edge = pair<int,int>;
using Tree = vector<Edge>;
struct Point {
    double x, y;
    Point operator+(Point q) const { return {x+q.x,y+q.y}; }
    Point operator-(Point q) const { return {x-q.x,y-q.y}; }
    Point operator*(double k) const { return {x*k,y*k}; }
    double norm2() const { return x*x+y*y; }
};
struct Box {
    int lx,rx,ly,ry;
    Point clip(Point p) const {
        return {clamp(p.x,double(lx),double(rx)),clamp(p.y,double(ly),double(ry))};
    }
};
struct Rule { int a,b,c,d; };  // dist(a,b) <= dist(c,d)
struct Solver {
    Timer timer;
    int n,m,Q,L,W,used=0;
    vector<int> size,group,slot,at;  // group[枠] は固定、slot[枠] が都市、at はその逆
    vector<Box> box;
    vector<Point> pos;
    vector<double> variance;
    vector<Rule> rules;
    vector<vector<int>> cost,near;
    Tree sorted_edges;
    mt19937 rng{45};
    double rand01() { return rng()/4294967296.0; }

    Tree ask(const vector<int>& v) {
        assert(used<Q && v.size()>=2 && int(v.size())<=L);
        ++used;
        cout << "? " << v.size();
        for (int u:v) cout << ' ' << u;
        cout << endl;
        Tree t(v.size()-1);
        for (auto& [a,b]:t) if (!(cin>>a>>b) || a<0 || b<0) exit(1);
        return t;
    }

    // ① 質問木の 2 点を結ぶ道にある各辺は、2 点間の直通辺より長くない。
    void observe(int count) {
        vector<int> seen(n);
        vector<vector<int>> together(n,vector<int>(n));
        for (int q=0;q<count;++q) {
            // 半分の応答でいったん位置を推定し、後半は推定結果を使って近傍を選ぶ。
            if (q==count/2) estimate(6);
            int root=0;
            double best=-1;
            for (int v=0;v<n;++v) {
                double value=(100+sqrt(variance[v]))*(1+rand01())/(1+seen[v]);
                if (value>best) best=value,root=v;
            }
            vector<pair<double,int>> rank;
            for (int v=0;v<n;++v) if (v!=root) {
                double d=sqrt((pos[root]-pos[v]).norm2());
                rank.emplace_back((d+100)*(0.75+0.5*rand01())*(1+0.6*together[root][v]),v);
            }
            partial_sort(rank.begin(),rank.begin()+L-1,rank.end());
            vector<int> v{root};
            for (int i=0;i<L-1;++i) v.push_back(rank[i].second);
            vector<vector<int>> adj(n);
            for (auto [a,b]:ask(v)) {
                adj[a].push_back(b);
                adj[b].push_back(a);
            }
            for (int src:v) {
                ++seen[src];
                for (int u:v) ++together[src][u];
                vector<int> par(n,-1),order{src};
                for (int i=0;i<int(order.size());++i) {
                    int a=order[i];
                    for (int b:adj[a]) if (b!=par[a]) {
                        par[b]=a;
                        order.push_back(b);
                    }
                }
                for (int dst:v) if (src<dst && par[dst]!=src)
                    for (int u=dst;u!=src;u=par[u])
                        rules.push_back({u,par[u],src,dst});
            }
        }
    }

    // ② 長方形の中から複数回出発し、矛盾する距離関係を少しずつ直す。
    // 切り捨て・同距離もあるので、不等式は位置推定の目安にだけ使う。
    void estimate(int limit) {
        vector<Point> sum(n);
        vector<double> sq(n),mobility(n);
        for (int i=0;i<n;++i) mobility[i]=max(1.0,variance[i]);
        int samples=0;
        vector<Point> opposite;
        for (int t=0;t<limit && !timer.is_over(520);++t) {
            vector<Point> p;
            // 長方形の中心に対して対称な初期値を組にして偏りを抑える。
            if (t%2==0) {
                opposite.clear();
                for (auto [lx,rx,ly,ry]:box) {
                    double x=lx+(rx-lx)*rand01(),y=ly+(ry-ly)*rand01();
                    p.push_back({x,y});
                    opposite.push_back({lx+rx-x,ly+ry-y});
                }
            } else p=opposite;
            for (int pass=0;pass<14;++pass) {
                shuffle(rules.begin(),rules.end(),rng);
                for (auto [a,b,c,d]:rules) {
                    auto u=p[a]-p[b], v=p[c]-p[d];
                    double x=sqrt(u.norm2()+1e-6),y=sqrt(v.norm2()+1e-6);
                    if (x+30<=y) continue;
                    double step=(x+30-y)*0.72/(mobility[a]+mobility[b]+mobility[c]+mobility[d]);
                    u=u*(step/x);
                    v=v*(step/y);
                    p[a]=box[a].clip(p[a]-u*mobility[a]);
                    p[b]=box[b].clip(p[b]+u*mobility[b]);
                    p[c]=box[c].clip(p[c]+v*mobility[c]);
                    p[d]=box[d].clip(p[d]-v*mobility[d]);
                }
            }
            for (int i=0;i<n;++i) {
                sum[i]=sum[i]+p[i];
                sq[i]+=p[i].norm2();
            }
            ++samples;
        }
        if (samples>1) for (int i=0;i<n;++i) {
            pos[i]=sum[i]*(1.0/samples);
            variance[i]=max(0.0,sq[i]/samples-pos[i].norm2());
        }
    }

    // ③ 近い都市が並びやすい Hilbert 順で、最初から全組の定員を満たす。
    void initialize() {
        vector<uint64_t> key;
        for (auto p:pos) key.push_back(hilbert_order_2d(int(p.x),int(p.y),14));
        for (int g=0;g<m;++g) group.insert(group.end(),size[g],g);
        slot.resize(n);
        iota(slot.begin(),slot.end(),0);
        sort(slot.begin(),slot.end(),[&](int i,int j){return key[i]<key[j];});
        cost.assign(n,vector<int>(n));
        near.resize(n);
        for (int i=0;i<n;++i) for (int j=0;j<i;++j) {
            double d2=(pos[i]-pos[j]).norm2()+0.85*(variance[i]+variance[j]);
            cost[i][j]=cost[j][i]=int(sqrt(d2)+0.5);
            sorted_edges.emplace_back(i,j);
        }
        sort(sorted_edges.begin(),sorted_edges.end(),[&](Edge a,Edge b) {
            return cost[a.first][a.second]<cost[b.first][b.second];
        });
        for (auto [a,b]:sorted_edges) {
            near[a].push_back(b);
            near[b].push_back(a);
        }
        at.resize(n);
    }
    // 全辺は一度だけソート。都市の所属が変わったら、組内の辺だけで Kruskal。
    Tree forest() {
        for (int i=0;i<n;++i) at[slot[i]]=i;
        Dsu uf(n);
        Tree t;
        for (auto [a,b]:sorted_edges) {
            int i=at[a],j=at[b];
            if (group[i]==group[j] && uf.unite(i,j)) t.emplace_back(i,j);
            if (int(t.size())==n-m) break;
        }
        return t;
    }

    // ④ 木を一時的に固定し、2 都市の交換と 3 都市の巡回を差分評価。
    // 各ラウンドの最良状態で木を張り直すと、推定値はさらに改善するか不変。
    void improve() {
        if (m==1) return;
        SimulatedAnnealing sa(75,1.0,45);
        auto weight=[&](int,int a,int b){return cost[a][b];};
        constexpr int rounds=24, steps=45000;
        for (int round=0;round<rounds && !timer.is_over(1310);++round) {
            auto t=forest();
            EdgeBatchDelta delta(n,t);
            long long value=0;
            for (auto [i,j]:t) value+=weight(0,slot[i],slot[j]);
            long long best=value;
            vector<int> keep=slot;
            vector<Edge> edits;
            edits.reserve(3);
            for (int it=0;it<steps;++it) {
                if (it%256==0) {
                    if (timer.is_over(1310)) break;
                    sa.set_progress((round+double(it)/steps)/rounds);
                }
                int a=rng()%n,b=near[a][rng()%min(n-1,24)];
                int i=at[a],j=at[b];
                if (group[i]==group[j]) continue;
                edits={{i,b},{j,a}};
                if (rng()%5==0) {
                    int c=near[b][rng()%min(n-1,16)];
                    if (c==a) continue;
                    edits[1].second=c;
                    edits.emplace_back(at[c],a);
                }
                auto d=delta.delta(slot,edits,weight);
                if (!sa.accept(-d)) continue;
                delta.apply(slot,edits);
                for (auto [p,u]:edits) at[u]=p;
                value+=d;
#ifdef AHC_VERIFY
                long long check=0;
                for (auto [u,v]:t) check+=cost[slot[u]][slot[v]];
                assert(check==value);
#endif
                if (value<best) best=value,keep=slot;
            }
            slot.swap(keep);
        }
    }

    // ⑤ 異なる組から都市を 1 個ずつ外し、各組に 1 個ずつ戻す最小費用割当。
    // 行ごとに「残した都市 + 候補 1 個」の MST 長を計算する。
    int price(const vector<int>& core,int v) const {
        int d[48];
        int k=int(core.size());
        for (int j=0;j<k;++j) d[j]=cost[v][core[j]];
        int total=0;
        for (int step=0;step<k;++step) {
            int u=int(min_element(d,d+k)-d);
            total+=d[u];
            d[u]=1000000;
            for (int j=0;j<k;++j)
                if (d[j]<1000000) d[j]=min(d[j],cost[core[u]][core[j]]);
        }
        return total;
    }

    // 同じ組に複数の候補を戻す費用を一括計算する。コアの MST は 1 回でよい。
    // その木と新しい都市からの星だけを残し、子から順に三角形を縮める。
    void prices(const vector<int>& core,const vector<int>& x,vector<int>& row) const {
        int k=int(core.size());
        if (k==0) return;  // 1 都市の組は費用 0
        int d[48],parent[48],order[48];
        bool fixed[48]{};
        fill_n(d,k,1000000);
        d[0]=0;
        for (int i=0;i<k;++i) {
            int u=-1;
            for (int j=0;j<k;++j) if (!fixed[j] && (u<0 || d[j]<d[u])) u=j;
            fixed[u]=true;
            order[i]=u;
            for (int j=0;j<k;++j) if (!fixed[j] && cost[core[u]][core[j]]<d[j]) {
                d[j]=cost[core[u]][core[j]];
                parent[j]=u;
            }
        }
        for (int j=0;j<int(x.size());++j) {
            int reach[48]{};
            for (int i=0;i<k;++i) reach[i]=cost[x[j]][core[i]];
            int sum=0;
            for (int i=k-1;i>0;--i) {
                int u=order[i],p=parent[u];
                // 葉をつなぐ安い辺を確定。もう一方は親から新都市への並行辺になる。
                sum+=min(d[u],reach[u]);
                reach[p]=min(reach[p],max(d[u],reach[u]));
            }
            row[j]=sum+reach[0];
#ifdef AHC_VERIFY
            assert(row[j]==price(core,x[j]));
#endif
        }
    }

    void reassign() {
        if (m<2) return;
        vector<vector<int>> slots(m);
        for (int i=0;i<n;++i) {
            at[slot[i]]=i;
            slots[group[i]].push_back(i);
        }
        vector<int> core,chosen;
        for (int step=0;step<12000 && !timer.is_over(1450);++step) {
            chosen.clear();
            int a=rng()%n;
            for (int z=0;z<30 && chosen.size()<8;++z) {
                int b=z==0 ? a : near[a][rng()%min(n-1,48)];
                int j=at[b],g=group[j];
                if (size[g]>48) continue;
                bool ok=true;
                for (int p:chosen) if (group[p]==g) ok=false;
                if (ok) chosen.push_back(j);
            }
            int k=int(chosen.size());
            if (k<2) continue;
            vector<vector<int>> w(k,vector<int>(k));
            vector<int> x;
            for (int i:chosen) x.push_back(slot[i]);
            for (int i=0;i<k;++i) {
                core.clear();
                for (int p:slots[group[chosen[i]]]) if (p!=chosen[i]) core.push_back(slot[p]);
                prices(core,x,w[i]);
            }
            auto assign=hungarian_minimum_assignment(w);
            int gain=0;
            for (int i=0;i<k;++i) gain+=w[i][i]-w[i][assign[i]];
            if (gain>0) for (int i=0;i<k;++i) {
                slot[chosen[i]]=x[assign[i]];
                at[x[assign[i]]]=chosen[i];
            }
        }
    }

    // ⑥ 小さな隣接 2 組は、定員を保つ全ての分け方を調べて推定総長を最小化。
    void repartition() {
        if (m<2) return;
        vector<vector<int>> slots(m);
        for (int i=0;i<n;++i) slots[group[i]].push_back(i);
        vector<int> version(m);
        vector<int> last(m*m,-1);
        vector<int> x,y;
        x.reserve(12);
        y.reserve(12);
        for (int step=0;step<24000 && !timer.is_over(1550);++step) {
            int a=rng()%n,b=near[a][rng()%min(n-1,20)];
            int g=group[at[a]],h=group[at[b]];
            if (g>h) swap(g,h);
            int s=size[g],k=s+size[h];
            if (g==h || min(s,k-s)<2 || k>12) continue;
            if (last[g*m+h]==version[g]+version[h]) continue;
            vector<int> p=slots[g];
            p.insert(p.end(),slots[h].begin(),slots[h].end());
            int best=0,chosen=0;
            for (int mask=(1<<s)-1;mask<(1<<k);++mask) {
                if (popcount(unsigned(mask))!=s || (2*s==k && !(mask&1))) continue;
                x.clear();
                y.clear();
                for (int j=0;j<k;++j) ((mask>>j)&1 ? x:y).push_back(slot[p[j]]);
                int u=x.back(),v=y.back();
                x.pop_back();
                y.pop_back();
                int val=price(x,u)+price(y,v);
                if (!chosen || val<best) best=val,chosen=mask;
            }
            if (chosen!=(1<<s)-1) {
                ++version[g];
                ++version[h];
                vector<int> fresh(k);
                int i=0,j=s;
                for (int t=0;t<k;++t) fresh[chosen>>t&1 ? i++:j++]=slot[p[t]];
                for (int t=0;t<k;++t) {
                    slot[p[t]]=fresh[t];
                    at[fresh[t]]=p[t];
                }
            }
            last[g*m+h]=version[g]+version[h];
        }
    }

    // ⑦ 小組は丸ごと質問。大組は今の木の連結部分を切り出して質問し、
    // その内部の木だけを置き換える。同じ所属のまま真の道路長は悪化しない。
    void finish() {
        vector<vector<int>> members(m);
        vector<Tree> road(m);
        for (int i=0;i<n;++i) members[group[i]].push_back(slot[i]);
        for (auto [i,j]:forest()) road[group[i]].emplace_back(slot[i],slot[j]);
        for (int h=0;h<m;++h) if (size[h]>=3 && size[h]<=L)
            road[h]=ask(members[h]);
        vector<int> seen(n);
        while (used<Q && !timer.is_over(1700)) {
            double best=-1;
            int h=-1,root=-1;
            for (int g=0;g<m;++g) if (size[g]>L) for (int v:members[g]) {
                double value=(100+sqrt(variance[v]))/(1+seen[v]);
                if (value>best) best=value,h=g,root=v;
            }
            if (h<0) break;
            vector<vector<int>> adj(n);
            for (auto [a,b]:road[h]) {
                adj[a].push_back(b);
                adj[b].push_back(a);
            }
            vector<char> inside(n);
            vector<int> part{root};
            inside[root]=1;
            while (int(part.size())<L) {
                double key=-1;
                int next=-1;
                for (int u:part) for (int v:adj[u]) if (!inside[v]) {
                    double value=(100+cost[u][v]+sqrt(variance[v]))/(1+seen[v]);
                    if (value>key) key=value,next=v;
                }
                inside.at(next)=1;
                part.push_back(next);
            }
            for (int v:part) ++seen[v];
            auto exact=ask(part);
            erase_if(road[h],[&](Edge e){return inside[e.first] && inside[e.second];});
            road[h].insert(road[h].end(),exact.begin(),exact.end());
        }
        cout << "!\n";
        for (int g=0;g<m;++g) {
            for (int i=0;i<size[g];++i) cout << members[g][i] << (i+1==size[g]?'\n':' ');
            for (auto [a,b]:road[g]) cout << a << ' ' << b << '\n';
        }
        cout << flush;
    }

    void run() {
        if (!(cin>>n>>m>>Q>>L>>W)) return;
        size.resize(m);
        int reserve=0;
        for (int& x:size) {
            cin>>x;
            reserve+=(3<=x && x<=L);
        }
        box.resize(n);
        for (auto& b:box) {
            cin>>b.lx>>b.rx>>b.ly>>b.ry;
            pos.push_back({(b.lx+b.rx)*0.5,(b.ly+b.ry)*0.5});
            double w=b.rx-b.lx,h=b.ry-b.ly;
            variance.push_back((w*w+h*h)/12);
        }
        // 3 点しか聞けないときは、質問を最後の道路の張り替えに使う。
        if (L>=4) {
            observe(min(Q-reserve,int(Q*(0.25+0.03*L))));
            estimate(12);
        }
        initialize();
#ifndef AHC_INITIAL
        improve();
#ifndef AHC_SA_ONLY
        reassign();
        repartition();
#endif
#endif
        finish();
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    Solver().run();
}
