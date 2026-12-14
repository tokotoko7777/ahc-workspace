// g++ -std=c++23 dynamic_paths_test.cpp -o dynamic_paths_test
#define AHC017_NO_MAIN
#include "sampled_paths.cpp"
#include <stdexcept>
void need(bool v,const char* s){if(!v)throw std::runtime_error(s);}
std::vector<int> oracle(const Roads& r,const std::vector<int>& day,int src,int block) {
    struct Link{int to,w;};
    std::vector<std::vector<Link>> a(r.n);
    for(int i=0;i<r.m;++i) if(day[i]!=block){
        auto e=r.e[i];a[e.a].push_back({e.b,e.w});a[e.b].push_back({e.a,e.w});
    }
    using E=std::pair<int,int>;
    std::priority_queue<E,std::vector<E>,std::greater<E>> q;
    std::vector<int>d(r.n,INF_D);d[src]=0;q.emplace(0,src);
    while(!q.empty()){
        auto [w,x]=q.top();q.pop();
        if(w!=d[x])continue;
        for(auto z:a[x])if(w+z.w<d[z.to]) {
            d[z.to]=w+z.w;q.emplace(d[z.to],z.to);
        }
    }
    return d;
}
void witness(const Graph& g,const std::vector<int>& x,int block,const Tree& t) {
    need(t.parent[t.source]==-1&&t.dist[t.source]==0,"source witness");
    for(int u=0;u<g.n;++u)if(u!=t.source) {
        int id=t.parent[u];
        need(id>=0&&x[id]!=block,"parent is closed");
        auto e=g.e[id];
        int p=e.a^e.b^u;
        need((u==e.a||u==e.b)&&t.dist[p]+e.w==t.dist[u]&&t.tin[p]<t.tin[u]&&t.tout[p]>=t.tout[u],
             "tree witness no longer valid");
    }
}
int main() {
    {
        Roads r;
        r.n=6;r.d=3;r.k=4;
        for(int i=0;i<r.n;++i)r.e.push_back({i,(i+1)%r.n,1});
        r.m=r.e.size();std::vector<int> d{0,1,1,2,2,2};
        Graph g(r);Distances dd(g,d);Tree t;Patch p;UpdateStats s;
        need(dd.initialize(t,0,0),"init cycle");
        d[2]=0;
        dd.update(t,0,-1,2,p,s);
        need(p.changed&&!p.connected&&s.unreachable==1,"cycle closure should disconnect");
    }
    SearchRng rng{0x9a9827321ULL};
    int games=0,queries=0,misses=0,accepted=0,skips=0,rebuilds=0;
    for(int attempt=0;attempt<380;++attempt){
        Roads r;r.n=6+rng.next()%39;r.d=4;r.k=r.n;
        std::vector<char> used(r.n*r.n);
        auto add=[&](int p,int q,int w){
            if(p==q||used[p*r.n+q])return;
            used[p*r.n+q]=used[q*r.n+p]=1;
            r.e.push_back({p,q,w});
        };
        for(int v=0;v<r.n;++v)add(v,(v+1)%r.n,1+rng.next()%12);
        for(int j=0;j<5*r.n;++j)add(rng.next()%r.n,rng.next()%r.n,1+rng.next()%12);
        r.m=r.e.size();
        std::vector<int> day(r.m);
        for(int i=0;i<r.m;++i)day[i]=rng.next()%r.d;
        Graph g(r);Distances dist(g,day);
        std::vector<Tree> t(r.d);
        int source=rng.next()%r.n;
        bool ok=true;
        for(int j=0;j<r.d;++j) ok&=dist.initialize(t[j],source,j);
        if(!ok)continue;
        ++games;
        for(int j=0;j<95;++j){
            int a=rng.next()%r.m,b=rng.next()%r.m;
            Proposal p{a,b,day[a],day[b],bool(rng.next()%3)};
            if(p.da==p.db)continue;
            apply_move(day,p);
            Patch d0,d1;UpdateStats s;
            dist.update(t[p.da],p.da,p.a,p.swap?p.b:-1,d0,s);
            dist.update(t[p.db],p.db,p.swap?p.b:-1,p.a,d1,s);
            auto u=oracle(r,day,source,p.da),v=oracle(r,day,source,p.db);
            for(int k=0;k<r.n;++k){
                need(u[k]==(d0.changed?d0.dist[k]:t[p.da].dist[k]),"exact update mismatch in first day");
                need(v[k]==(d1.changed?d1.dist[k]:t[p.db].dist[k]),"exact update mismatch in second day");
            }
            need(d0.sum==std::accumulate(u.begin(),u.end(),I64(0))&&d1.sum==std::accumulate(v.begin(),v.end(),I64(0)),"sum");
            queries+=2;skips+=s.skips;rebuilds+=s.subtrees;misses+=s.unreachable;
            if(d0.connected&&d1.connected&&(rng.next()&1)){
                dist.commit(t[p.da],d0);dist.commit(t[p.db],d1);
                witness(g,day,p.da,t[p.da]);witness(g,day,p.db,t[p.db]);++accepted;
            }else{
                undo_move(day,p);
                witness(g,day,p.da,t[p.da]);witness(g,day,p.db,t[p.db]);
            }
        }
    }
    need(games>250&&queries>30000&&skips>5000&&rebuilds>500&&accepted>5000,"not enough cases");
    std::cout<<games<<" random graphs, "<<queries<<" day updates match fresh Dijkstra, "<<skips
             <<" no-distance skips, "<<rebuilds<<" subtree rebuilds, "<<misses
             <<" disconnected proposals, "<<accepted<<" commits, explicit disconnected cycle passed\n";
}

