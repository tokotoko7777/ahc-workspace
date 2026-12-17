#pragma GCC optimize("O3")
#include <bits/stdc++.h>
using namespace std;
using ll=long long;
using ui=uint32_t;
constexpr int INF=1'000'000'000;
struct Edge {int u,v,w;};
struct Arc {int v,w,id;};
struct Work {
    ll sources=0,push=0,pop=0,relax=0,pair_terms=0;
    ll tarjan_arcs=0,incidence_arcs=0,block_edge_visits=0;
    ll components=0,blocks=0,max_block=0,bridges=0,unreachable_pairs=0;
    ll duplicated_block_vertices=0;
};
struct Heap {
    using Pair=pair<ui,int>;
    array<vector<Pair>,32> buckets;
    ui floor=0;
    int size=0;
    void clear(){for(auto& q:buckets)q.clear();floor=0;size=0;}
    void add(ui d,int x){assert(floor<=d);buckets[bit_width(d^floor)].emplace_back(d,x);++size;}
    Pair pop(){
        if(buckets[0].empty()){
            int i=1;while(buckets[i].empty())++i;
            auto& z=buckets[i];ui new_min=UINT_MAX;
            for(auto[a,b]:z)new_min=min(new_min,a);
            floor=new_min;
            for(auto[a,b]:z)buckets[bit_width(floor^a)].emplace_back(a,b);
            z.clear();
        }
        auto p=buckets[0].back();buckets[0].pop_back();--size;return p;
    }
};
using Graph=vector<vector<Arc>>;
Graph make_graph(int n,const vector<Edge>& e){
    Graph g(n);int id=0;
    for(auto[u,v,w]:e){
        assert(0<=u && u<n && 0<=v && v<n && u!=v && 1<=w && w<=1'000'000);
        g[u].push_back({v,w,id});g[v].push_back({u,w,id});++id;
    }
    return g;
}
ll weighted(const Graph& g,const vector<int>& q,Work& W,bool count_unreachable){
    const int n=g.size();Heap h;vector<ui> dist(n);
    ll s=0;
    for(int a=0;a+1<n;++a){
        h.clear();fill(dist.begin(),dist.end(),INF);
        h.add(dist[a]=0,a);++W.sources;++W.push;
        while(h.size){
            const auto[d,u]=h.pop();++W.pop;
            if(d!=dist[u])continue;
            for(auto e:g[u]){
                ++W.relax;
                if(d+e.w<dist[e.v]){h.add(dist[e.v]=d+e.w,e.v);++W.push;}
            }
        }
        for(int b=a+1;b<n;++b){
            ++W.pair_terms;
            if(count_unreachable)W.unreachable_pairs+=dist[b]==INF;
            else assert(dist[b]!=INF);
            s+=ll(q[a])*q[b]*dist[b];
        }
    }
    return s;
}
ll direct(const Graph& g,Work& W){
    return weighted(g,vector<int>(g.size(),1),W,true);
}
struct PortBlocks{
    vector<vector<int>> edges;
    vector<vector<int>> verts;
    vector<vector<int>> portals;
    ll unreachable_pairs=0;
};
PortBlocks extract(const Graph& g,const vector<Edge>& e,Work& W){
    int n=g.size();
    PortBlocks z;
    int clock=0;vector<int> order(n,0),low(n),stk;
    auto dfs=[&](auto& self,int u,int from)->void{
        order[u]=low[u]=++clock;
        for(auto [v,w,id]:g[u]){
            ++W.tarjan_arcs;
            if(id==from)continue;
            if(order[v]==0){
                stk.push_back(id);self(self,v,id);low[u]=min(low[u],low[v]);
                if(low[v]>=order[u]){
                    auto& b=z.edges.emplace_back();
                    while(true){
                        assert(!stk.empty());
                        int x=stk.back();stk.pop_back();b.push_back(x);
                        if(x==id)break;
                    }
                }
            }else if(order[v]<order[u]){
                stk.push_back(id);low[u]=min(low[u],order[v]);
            }
        }
    };
    for(int u=0;u<n;++u)if(order[u]==0){dfs(dfs,u,-1);assert(stk.empty());}
    int B=z.edges.size();
    z.verts.resize(B);z.portals.resize(B);
    vector<vector<int>> inc(n+B);
    vector<int> seen(n,-1);
    for(int b=0;b<B;++b){
        auto& ids=z.edges[b];sort(ids.begin(),ids.end()); // stable edge traversal
        for(int id:ids){
            ++W.block_edge_visits;
            for(int v:{e[id].u,e[id].v})if(seen[v]!=b){
                seen[v]=b;z.verts[b].push_back(v);
            }
        }
        auto& a=z.verts[b];sort(a.begin(),a.end());
        int k=a.size();
        assert(k>=2);
        W.max_block=max(W.max_block,ll(k));W.bridges+=ids.size()==1;
        W.duplicated_block_vertices+=k;
        for(int v:a){inc[v].push_back(n+b);inc[n+b].push_back(v);}
    }
    W.blocks=B;
    // Incidence graph original vertices + 0-mass block nodes, one tree per
    // original connected component. Original articulation mass is used once.
    vector<int> parent(n+B,-2),sub(n+B),csize(n+B),seq;
    int previous_vertices=0;
    for(int root=0;root<n;++root)if(parent[root]==-2){
        parent[root]=-1;seq.clear();seq.push_back(root);
        int component_vertices=0,incidence_degree=0;
        for(size_t q=0;q<seq.size();++q){
            const int u=seq[q];
            sub[u]=u<n;component_vertices+=sub[u];
            for(int v:inc[u]){
                ++W.incidence_arcs;++incidence_degree;
                if(v==parent[u])continue;
                assert(parent[v]==-2);parent[v]=u;seq.push_back(v);
            }
        }
        assert(incidence_degree==2*(int(seq.size())-1));
        for(auto it=seq.rbegin();it!=seq.rend();++it){
            int u=*it;
            csize[u]=component_vertices;
            if(parent[u]!=-1)sub[parent[u]]+=sub[u];
        }
        assert(sub[root]==component_vertices);
        z.unreachable_pairs+=ll(previous_vertices)*component_vertices;previous_vertices+=component_vertices;
        ++W.components;
    }
    assert(previous_vertices==n);
    W.unreachable_pairs=z.unreachable_pairs;
    for(int b=0;b<B;++b){
        int k=n+b,s=0;
        for(int v:z.verts[b]){
            int q;
            if(parent[v]==k)q=sub[v];
            else{assert(parent[k]==v);q=csize[k]-sub[k];}
            assert(q>0);s+=q;z.portals[b].push_back(q);
        }
        assert(s==csize[k]);
    }
    return z;
}
ll blocks(const Graph& g,const vector<Edge>& e,Work& W){
    PortBlocks z=extract(g,e,W);
    ll s=z.unreachable_pairs*INF;
    vector<int> local(g.size());
    for(size_t b=0;b<z.edges.size();++b){
        const auto& v=z.verts[b];const auto& ids=z.edges[b];const auto& q=z.portals[b];
        if(v.size()==2){
            assert(!ids.empty());
            int w=INF;
            for(int id:ids){++W.block_edge_visits;w=min(w,e[id].w);}
            ++W.pair_terms;s+=ll(w)*q[0]*q[1];
            continue;
        }
        // One read of each retained edge index. Keep ascending order, as in direct.
        Graph h(v.size());
        for(int j=0;j<int(v.size());++j)local[v[j]]=j;
        for(int id:ids){
            ++W.block_edge_visits;
            auto [a,c,w]=e[id];a=local[a];c=local[c];
            h[a].push_back({c,w,id});h[c].push_back({a,w,id});
        }
        s+=weighted(h,q,W,false);
    }
    return s;
}
ll floyd(int n,const vector<Edge>& e){
    vector<vector<ll>> d(n,vector<ll>(n,INF));
    for(int a=0;a<n;++a)d[a][a]=0;
    for(auto[a,b,w]:e)d[a][b]=d[b][a]=min(d[a][b],ll(w));
    for(int k=0;k<n;++k)for(int a=0;a<n;++a)for(int b=0;b<n;++b)d[a][b]=min(d[a][b],d[a][k]+d[k][b]);
    ll z=0;
    for(int a=0;a<n;++a)for(int b=a+1;b<n;++b)z+=d[a][b];
    return z;
}
void one_line(int day,const vector<Edge>& e,const Graph& g,bool unit, bool emit){
    Work a,b;
    const ll x=direct(g,a),y=blocks(g,e,b);
    assert(x==y && a.unreachable_pairs==b.unreachable_pairs);
    if(unit)assert(x==floyd(g.size(),e));
    if(!emit)return;
    cout<<day<<','<<g.size()<<','<<e.size()<<','<<x<<','<<y<<','<<b.components<<','<<b.unreachable_pairs
        <<','<<b.blocks<<','<<b.max_block<<','<<b.bridges<<','<<b.duplicated_block_vertices
        <<','<<a.sources<<','<<b.sources<<','<<a.relax<<','<<b.relax<<','<<a.push<<','<<b.push
        <<','<<a.pop<<','<<b.pop<<','<<a.pair_terms<<','<<b.pair_terms<<','<<b.tarjan_arcs<<','<<b.incidence_arcs
        <<','<<b.block_edge_visits<<'\n';
}
int units(){
    using ES=vector<Edge>;
    vector<pair<int,ES>> test={
        {1,{}}, {2,{{0,1,10},{0,1,3}}},
        {5,{{0,1,1},{1,2,1},{2,0,1},{0,3,1},{3,4,1},{4,0,1}}},
        {6,{{0,1,3},{1,2,7},{2,0,2},{1,3,1},{3,4,2},{4,5,6},{5,3,1}}},
        {7,{{0,1,3},{1,2,7},{2,3,2},{3,4,5},{4,5,1},{5,6,2},{6,0,6},{0,3,2},{1,4,5}}},
        {4,{{0,1,7},{2,3,3}}},
        {7,{{0,1,3},{1,2,7},{2,0,2},{1,3,1},{1,3,5},{3,4,2},{4,5,6},{5,3,1},{5,6,4}}},
    };
    int exhaustive=0,random_count=0,disconnected=0;
    auto check=[&](int n,const ES& e){
        const auto g=make_graph(n,e);one_line(0,e,g,true,false);
        Work W;blocks(g,e,W);disconnected+=W.components>1;
    };
    for(auto [n,e]:test){
        for(int m=0;m<(1<<e.size());++m){
            ES f;
            for(int i=0;i<int(e.size());++i)if((m>>i)&1)f.push_back(e[i]);
            check(n,f);++exhaustive;
        }
    }
    mt19937 rng(0x17122026);
    for(int k=0;k<600;++k){
        int n=2+rng()%9;ES e;
        int m=rng()%24;
        for(int i=0;i<m;++i){
            int a=rng()%n,b=rng()%n;if(a==b)b=(b+1)%n;
            e.push_back({a,b,int(1+rng()%40)});
        }
        check(n,e);++random_count;
    }
    Work art,disc,single,plain;
    const auto [an,ae]=test[2];
    assert(blocks(make_graph(an,ae),ae,art)==14 && art.blocks==2 && art.duplicated_block_vertices==6);
    const auto [dn,de]=test[5];
    assert(blocks(make_graph(dn,de),de,disc)==4LL*INF+10 && disc.unreachable_pairs==4);
    const auto [sn,se]=test[4];const auto sg=make_graph(sn,se);
    assert(blocks(sg,se,single)==direct(sg,plain) && single.blocks==1 && single.relax==plain.relax && single.pop==plain.pop);
    cout<<"exhaustive_closed_subsets="<<exhaustive<<" randomized_multigraphs="<<random_count
        <<" disconnected="<<disconnected<<" bowtie_correct=14 bowtie_unweighted_blocks=6"
        <<" disconnected_pair_sum="<<4LL*INF+10<<" single_block_relax="<<single.relax<<" both_exact\n";
    return 0;
}
int main(int argc,char**argv){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    if(argc==2 && string(argv[1])=="unit")return units();
    if(argc!=3)return 1;
    ifstream f(argv[1]),s(argv[2]);
    int n,m,D,K;
    if(!(f>>n>>m>>D>>K))return 2;
    assert(500<=n&&n<=1000&&5<=D&&D<=30);
    vector<Edge> e(m);
    vector<int> when(m),loads(D+1);
    for(int i=0;i<m;++i){
       auto& q=e[i];
       if(!(f>>q.u>>q.v>>q.w && s>>when[i]))return 3;
       --q.u;--q.v;assert(1<=when[i]&&when[i]<=D&&++loads[when[i]]<=K);
    }
    string ext;assert(!(s>>ext));
    cout<<"day,N,active_M,direct_pair_sum,block_pair_sum,components,unreachable_pairs,blocks,max_block,bridges,block_vertex_total,direct_sources,block_sources,direct_relax,block_relax,direct_push,block_push,direct_pop,block_pop,direct_pairs,block_pairs,tarjan_arcs,incidence_arcs,block_edge_visits\n";
    for(int d:{0,1,(D+1)/2,D}){
        vector<Edge> t;for(int j=0;j<m;++j)if(when[j]!=d)t.push_back(e[j]);
        auto g=make_graph(n,t);one_line(d,t,g,false,true);
    }
}
