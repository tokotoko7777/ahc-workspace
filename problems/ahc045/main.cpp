// AHC045 - Oracle-Guided Road Network Planning
// https://atcoder.jp/contests/ahc045/tasks/ahc045_a
// 枝の再割当と距離制約を使う練習解。公式テスターを通して標準入出力で対話する。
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
                double value=(80+sqrt(variance[v]))*(1+rand01())/(1+seen[v]);
                if (value>best) best=value,root=v;
            }
            vector<pair<double,int>> rank;
            for (int v=0;v<n;++v) if (v!=root) {
                double d=sqrt((pos[root]-pos[v]).norm2());
                // 同じ都市の組み合わせを避け、未観測で不確かな都市にも質問を回す。
                double novelty=(1+1.2*together[root][v])*sqrt((1.+seen[v])/(240+sqrt(variance[v])));
                rank.emplace_back((d+120)*(0.80+0.40*rand01())*novelty,v);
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
            if (limit==12 && t<6) initial.push_back(p);
            ++samples;
        }
        if (samples>1) for (int i=0;i<n;++i) {
            pos[i]=sum[i]*(1.0/samples);
            variance[i]=max(0.0,sq[i]/samples-pos[i].norm2());
        }
    }

    // 位置推定の補正。1 都市の仮座標を動かし、影響する順序制約だけを検算する。
    vector<vector<Point>> initial;
    void refine() {
        if (initial.empty() || rules.empty()) return;
        vector<int> index(n*n,-1);
        vector<vector<Edge>> incident(n);
        vector<vector<Edge>> test(n);
        int edges=0;
        auto id=[&](int a,int b) {
            int& i=index[min(a,b)*n+max(a,b)];
            if (i<0) {
                i=edges++;
                incident[a].emplace_back(i,b);
                incident[b].emplace_back(i,a);
            }
            return i;
        };
        for (auto [a,b,c,d]:rules) {
            int u=id(a,b),v=id(c,d);
            test[a].emplace_back(u,v);
            test[b].emplace_back(u,v);
            if (c!=a && c!=b) test[c].emplace_back(u,v);
            if (d!=a && d!=b) test[d].emplace_back(u,v);
        }
        vector<float> old(edges),next(edges);
        vector<int> order(n);
        iota(order.begin(),order.end(),0);
        vector<Point> sum(n);
        vector<double> sq(n),radius(n);
        for (int i=0;i<n;++i) radius[i]=sqrt(variance[i]+1.0);
        int samples=0;
        mt19937 state=rng;  // 補正後の探索で使う乱数列を固定する。
        for (auto& p:initial) {
            for (int i=0;i<n;++i) for (auto [e,v]:incident[i])
                if (v<i) old[e]=next[e]=sqrt((p[i]-p[v]).norm2());
            for (int t=0;t<30;++t) {
                if (timer.is_over(790)) break;
                shuffle(order.begin(),order.end(),rng);
                for (int i:order) {
                    if (test[i].empty()) continue;
                    auto [lx,rx,ly,ry]=box[i];
                    double z=radius[i]*(rng()%3==0 ? 0.36:1.20);
                    Point q={p[i].x+z*(2*rand01()-1),p[i].y+z*(2*rand01()-1)};
                    if (rng()%5==0) q={lx+(rx-lx)*rand01(),ly+(ry-ly)*rand01()};
                    if (q.x<lx || q.x>rx || q.y<ly || q.y>ry) continue;
                    for (auto [e,v]:incident[i]) next[e]=sqrt((q-p[v]).norm2());
                    // 距離の順序に反する量の総和をエネルギーとする。
                    // 連続距離・有限温度での近似なので真の座標を保証するものではない。
                    float d=0;
                    for (auto [u,v]:test[i]) {
                        d+=max(0.f,next[u]-next[v])-max(0.f,old[u]-old[v]);
                    }
                    double scale=(t<7 ? 30.:10.);
                    if (d<=0 || rand01()<exp(-d/scale)) {
                        p[i]=q;
                        for (auto [e,v]:incident[i]) old[e]=next[e];
                    } else {
                        for (auto [e,v]:incident[i]) next[e]=old[e];
                    }
                }
                if (t>=12 && t%3==0) {
                    ++samples;
                    for (int i=0;i<n;++i) {
                        sum[i]=sum[i]+p[i];
                        sq[i]+=p[i].norm2();
                    }
                }
            }
        }
        rng=state;
        if (samples>=12) for (int i=0;i<n;++i) if (!test[i].empty()) {
            auto mean=sum[i]*(1.0/samples);
            double var=max(0.,sq[i]/samples-mean.norm2());
            pos[i]=pos[i]*0.20+mean*0.80;
            variance[i]=0.20*variance[i]+0.80*var;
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
        // 問い合わせで判明した距離の順序を、辺ごとの推定費用にも反映する。
        for (int pass=0;pass<3;++pass) {
            for (auto [a,b,c,d]:rules) {
                int x=cost[a][b],y=cost[c][d];
                if (x+1000<y) continue;
                double u=1+variance[a]+variance[b],v=1+variance[c]+variance[d];
                int gap=x+int(0.30*sqrt(u+v)+0.5)-y;
                if (gap<=0) continue;
                int shift=min(x,int(gap*u/(u+v)+0.5));
                cost[a][b]=cost[b][a]=x-shift;
                cost[c][d]=cost[d][c]=y+gap-shift;
            }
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
        for (int round=0;round<rounds && !timer.is_over(1080);++round) {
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
                    if (timer.is_over(1080)) break;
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

#ifdef AHC_VERIFY
    // 解の合法性と、木の差分が元の費用で改善または同点であることを再検算。
    int objective() const {
        vector<int> p(n,-1);
        for (int i=0;i<n;++i) {
            assert(0<=slot[i] && slot[i]<n && p[slot[i]]<0);
            p[slot[i]]=group[i];
        }
        Dsu cc(n);
        int sum=0;
        for (auto [a,b]:sorted_edges)
            if (p[a]==p[b] && cc.unite(a,b)) sum+=cost[a][b];
        assert(cc.component_count()==m);
        return sum;
    }
#endif

    // ⑤ 木を一辺で切り、同じ個数の都市をまとめて再配置する。
    // 組全体も候補。丸ごと外した組は空になるので、遠くの枝も費用 0 で引き取れる。
    struct Cut { int g, l, r, d; bool outside; };
    void branches(double until,int rounds,int amplitude) {
        if (m<2 || timer.is_over(until)) return;
#ifdef AHC_VERIFY
        int original=objective();
#endif
        vector<vector<int>> city(m);
        for (int i=0;i<n;++i) city[group[i]].push_back(slot[i]);
        vector<vector<Cut>> cuts(m);
        vector<vector<int>> child(n);
        vector<int> dist(n),parent(n),alive(n);
        vector<int> dirty(m,1),total(m);
        auto rebuild=[&](int g) {
            auto& c=city[g];
            int k=int(c.size());
            for (int v:c) {
                child[v].clear();
                dist[v]=1000000;
                alive[v]=1;
            }
            int root=c[0];
            dist[root]=0;
            for (int i=0;i<k;++i) {
                int u=-1;
                for (int v:c) if (alive[v] && (u<0 || dist[v]<dist[u])) u=v;
                alive[u]=0;
                if (u!=root) child[parent[u]].push_back(u);
                for (int v:c) if (alive[v] && cost[u][v]<dist[v])
                    dist[v]=cost[u][v],parent[v]=u;
            }
            total[g]=0;
            for (int v:c) total[g]+=dist[v];
            c.clear();
            cuts[g].clear();
            auto dfs=[&](auto&& self,int v)->void {
                // DFS の順に並べたとき、切り出す枝は区間 [l,r) またはその補集合。
                int l=int(c.size());
                c.push_back(v);
                for (int u:child[v]) self(self,u);
                int r=int(c.size());
                cuts[g].push_back({g,l,r,dist[v],false});
                if (v!=root) cuts[g].push_back({g,l,r,dist[v],true});
            };
            dfs(dfs,root);
            dirty[g]=0;
        };
        vector<vector<Cut>> by(n+1);
        vector<int> active;
        int best=100000000;
        for (int step=0;step<=rounds;++step) {
            for (int g=0;g<m;++g) if (dirty[g]) rebuild(g);
            int sum=accumulate(total.begin(),total.end(),0);
            if (sum<best) {
                best=sum;
                int i=0;
                for (auto& c:city) for (int v:c) slot[i++]=v;
            }
            if (step==rounds || timer.is_over(until)) break;
            // 接続辺の見積もりだけに揺らぎを加える。記録するのは元の費用での最良解。
            int noise=int(amplitude*max(0.0,1-1.35*step/rounds));
            active.clear();
            for (auto& list:by) list.clear();
            for (auto& list:cuts) for (auto a:list) {
                int k=a.outside ? size[a.g]-(a.r-a.l):a.r-a.l;
                if (by[k].size()==1) active.push_back(k);
                by[k].push_back(a);
            }
            shuffle(active.begin(),active.end(),rng);
            bool moved=false;
            vector<double> key(m);
            vector<Cut> pick(m);
            for (int k:active) {
                if (timer.is_over(until)) break;
                vector<int> ids,free;
                for (auto a:by[k]) {
                    int g=a.g;
                    if (dirty[g]) continue;
                    double score=(a.d+30)*(0.2+rand01());
                    if (!key[g]) (size[g]==k?free:ids).push_back(g);
                    if (key[g]<score) key[g]=score,pick[g]=a;
                }
                for (int g:ids) key[g]=0;
                for (int g:free) key[g]=0;
                if (ids.empty() || ids.size()+free.size()<2) continue;
                shuffle(free.begin(),free.end(),rng);
                // 空の行は全て費用 0。回転した Hilbert 順で地域を分け、行列サイズを制限。
                if (free.size()>ids.size()) free.resize(ids.size());
                ids.insert(ids.end(),free.begin(),free.end());
                if (ids.size()>48) {
                    vector<uint64_t> code(m);
                    double rot=rand01()*6.28,co=cos(rot),si=sin(rot);
                    for (int g:ids) {
                        auto a=pick[g];
                        auto [x,y]=pos[city[g][a.outside?(a.l?0:a.r):a.l]];
                        x-=5000; y-=5000;
                        code[g]=hilbert_order_2d(int(8000+x*co-y*si),int(8000+x*si+y*co),14);
                    }
                    sort(ids.begin(),ids.end(),[&](int a,int b){return code[a]<code[b];});
                }
                for (int l=0;l<int(ids.size());l+=48) {
                    int h=min(48,int(ids.size())-l);
                    if (h<2) break;
                    vector<vector<int>> core(h),piece(h),w(h,vector<int>(h));
                    for (int i=0;i<h;++i) {
                        auto a=pick[ids[l+i]];
                        for (int j=0;j<size[a.g];++j)
                            ((a.outside!=(a.l<=j && j<a.r))?piece[i]:core[i]).push_back(city[a.g][j]);
                        assert(int(piece[i].size())==k);
                    }
                    // 元の木の内部辺は固定されている。比較するのは接続辺の長さだけ。
                    for (int i=0;i<h;++i) if (!core[i].empty()) for (int j=0;j<h;++j) {
                        int d=1000000;
                        for (int u:core[i]) for (int v:piece[j]) d=min(d,cost[u][v]);
                        w[i][j]=d+(noise ? int(rng()%noise):0);
                    }
                    auto assign=hungarian_minimum_assignment(w);
                    int gain=0;
                    for (int i=0;i<h;++i) gain+=w[i][i]-w[i][assign[i]];
                    if (gain<=0) continue;
                    moved=true;
                    for (int i=0;i<h;++i) if (i!=assign[i]) {
                        int g=ids[l+i];
                        auto& p=piece[assign[i]];
                        city[g]=move(core[i]);
                        city[g].insert(city[g].end(),p.begin(),p.end());
                        dirty[g]=1;
                    }
                }
            }
            if (!moved && !noise && step>12) break;
        }
        for (int i=0;i<n;++i) at[slot[i]]=i;
#ifdef AHC_VERIFY
        assert(objective()==best && best<=original);
#endif
    }

    // ⑥ 異なる組から都市を 1 個ずつ外し、各組に 1 個ずつ戻す最小費用割当。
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

    // ⑦ 小さな隣接 2 組は、定員を保つ全ての分け方を調べて推定総長を最小化。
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

    // ⑧ 小組は丸ごと質問。大組は今の木の連結部分を切り出して質問し、
    // その内部の木だけを置き換える。同じ所属のまま真の道路長は悪化しない。
    void finish() {
        vector<vector<int>> members(m);
        vector<Tree> road(m);
        for (int i=0;i<n;++i) members[group[i]].push_back(slot[i]);
        for (auto [i,j]:forest()) road[group[i]].emplace_back(slot[i],slot[j]);
        for (int h=0;h<m;++h) if (size[h]>=3 && size[h]<=L)
            road[h]=ask(members[h]);
        // 未検査の近道と木の経路の最大辺を比較し、短縮余地の大きい連結部分から聞く。
        vector<vector<unsigned char>> done(n,vector<unsigned char>(n));
        vector<vector<int>> adj(n);
        vector<double> sd(n);
        for (int i=0;i<n;++i) sd[i]=sqrt(variance[i]);
        auto potential=[&](int u,int v,int a,int b) {
            if (done[u][v]) return 0.0;
            // 推定の差と不確かさによる優先度。最終決定は問い合わせ結果を使う。
            double gap=cost[u][v]-cost[a][b];
            double width=1+0.46*(sd[u]+sd[v]+sd[a]+sd[b]);
            double z=max(0.,gap)/width;
            return max(0.,-gap)+0.40*width/((1+z)*(1+z)*(1+z));
        };
        vector<char> inside(n);
        vector<int> path(L);
        while (used<Q && !timer.is_over(1720)) {
            for (auto& c:adj) c.clear();
            for (int g=0;g<m;++g) if (size[g]>L)
                for (auto [a,b]:road[g]) adj[a].push_back(b),adj[b].push_back(a);
            double best=0;
            int h=-1;
            vector<int> part;
            auto dfs=[&](auto&& self,int u,int len,int a,int b)->void {
                path[len-1]=u;
                if (len>=3 && path[0]<u) {
                    double gain=potential(path[0],u,a,b);
                    if (gain>best) {
                        best=gain;
                        h=group[at[u]];
                        part.assign(path.begin(),path.begin()+len);
                    }
                }
                if (len>=min(5,L)) return;
                for (int v:adj[u]) if (len==1 || path[len-2]!=v) {
                    if (len==1 || cost[u][v]>cost[a][b]) self(self,v,len+1,u,v);
                    else self(self,v,len+1,a,b);
                }
            };
            for (int u=0;u<n;++u) if (!adj[u].empty()) dfs(dfs,u,1,u,u);
            if (h<0) break;
            for (int u:part) inside[u]=1;
            while (int(part.size())<L) {
                double top=-1;
                int add=-1;
                for (int u:part) for (int v:adj[u]) if (!inside[v]) {
                    double gain=0;
                    for (int w:part) if (w!=u) gain+=potential(w,v,u,v);
                    if (gain>top) top=gain,add=v;
                }
                inside.at(add)=1;
                part.push_back(add);
            }
            for (int a:part) for (int b:part) done[a][b]=1;
            auto exact=ask(part);
            erase_if(road[h],[&](Edge e){return inside[e.first] && inside[e.second];});
            road[h].insert(road[h].end(),exact.begin(),exact.end());
            for (int u:part) inside[u]=0;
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
            int big=0;
            for (int x:size) if (x>L) big+=x;
            int left=Q-reserve;
            // 小組を確定する質問は必ず残す。大組の都市数に応じて残りを配分。
            int base=min(left,int(Q*(min(0.81,0.39+0.038*L))));
            int count=max(base,left-(big+L-1)/L);
            if (count) {
                observe(count);
                estimate(12);
                refine();
            }
        }
        initialize();
#ifndef AHC_INITIAL
        improve();
#ifndef AHC_SA_ONLY
        branches(1220,115,180);
        reassign();
        branches(1500,45,0);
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
