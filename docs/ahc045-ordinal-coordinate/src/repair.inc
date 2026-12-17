#include <fstream>
namespace calibrated_repair045 {
using P=std::array<int,2>;
using Panel=std::vector<std::vector<P>>;
struct Stats {int considered=0,proved=0,estimated=0,cycles=0;};
struct R{int add,rem,s,proof,low,positive;};
static Edges from_particle(const std::vector<P>& panel,const std::vector<int>& names){
    const int n=names.size();
    std::vector<int> cost(n,1<<29),parent(n,-1);std::vector<char> used(n);
    Edges out;
    cost[0]=0;
    for(int j=0;j<n;++j){
      int u=-1;
      for(int k=0;k<n;++k)if(!used[k]&&(u<0||std::pair{cost[k],names[k]}<std::pair{cost[u],names[u]}))u=k;
      used[u]=1;if(j)out.emplace_back(names[u],parent[u]);
      for(int k=0;k<n;++k)if(!used[k]){
        const int w=ahc045_axis::isqrt(ahc045_axis::sq(panel[names[u]][0]-panel[names[k]][0])+
                                    ahc045_axis::sq(panel[names[u]][1]-panel[names[k]][1]));
        if(std::pair{w,names[u]}<std::pair{cost[k],parent[k]}){cost[k]=w;parent[k]=names[u];}
      }
    }
    return out;
}
static std::vector<Edges> read_original(const Model& m,const std::vector<std::vector<int>>& g){
    const char* name=getenv("AHC045_BASELINE_TREE");
    if(!name) return {};
    std::ifstream f(name);
    std::string line;
    while(std::getline(f,line)&&line!="!"){}
    assert(line=="!");
    std::vector<Edges> ret(m.m);
    for(int i=0;i<m.m;++i){
        for(int u:g[i]){int v;assert(f>>v&&v==u);}
        for(int z=1;z<int(g[i].size());++z){int a,b;assert(f>>a>>b);ret[i].emplace_back(a,b);}
    }
    return ret;
}
static void apply(const Model& m,const std::vector<int>& g,Edges& tree,const Panel& x,
                  const Edges& expected,int role,Stats& stats){
    if(int(g.size())<=m.limit)return;
    const int n=g.size(),N=m.n;
    std::vector<int> id(N,-1),par(n,-1),p_edge(n,-1),dep(n);
    for(int i=0;i<n;++i)id[g[i]]=i;
    std::vector<std::vector<std::pair<int,int>>> G(n);
    std::vector<int> t;
    for(auto [u,v]:tree){
        const int a=id[u],b=id[v],key=m.edge(u,v);
        assert(a>=0&&b>=0);
        G[a].emplace_back(b,key);G[b].emplace_back(a,key);t.push_back(key);
    }
    std::vector<int> queue{0};par[0]=0;
    for(int j=0;j<int(queue.size());++j){
        const int u=queue[j];
        for(auto [v,k]:G[u])if(par[v]<0){par[v]=u;p_edge[v]=k;dep[v]=dep[u]+1;queue.push_back(v);}
    }
    assert(int(queue.size())==n);
    std::map<int,std::array<int,8>> d;
    assert(x.size()==8);
    auto add_len=[&](int e){
        if(d.contains(e))return;
        auto& v=d[e];
        int u=e/m.n,w=e%m.n;
        for(int j=0;j<8;++j)
           v[j]=ahc045_axis::isqrt(ahc045_axis::sq(x[j][u][0]-x[j][w][0])+ahc045_axis::sq(x[j][u][1]-x[j][w][1]));
    };
    for(int v:t)add_len(v);
    std::vector<int> pool;
    auto insert=[&](const Edges& a){
        for(auto [u,v]:a)pool.push_back(m.edge(u,v));
    };
    insert(expected);
    for(auto& z:x)insert(from_particle(z,g));
    std::sort(pool.begin(),pool.end());pool.erase(std::unique(pool.begin(),pool.end()),pool.end());
    std::vector<R> proposals;
    for(int f:pool){
        if(std::find(t.begin(),t.end(),f)!=t.end())continue;
        const int u=f/N,v=f%N;
        assert(id[u]>=0&&id[v]>=0);
        add_len(f);
        const auto& after=d[f];
        const auto offer=[&](int e){
            ++stats.considered;
            const bool proof=m.upper[f]<m.lower[e]||
                std::binary_search(m.inequalities.begin(),m.inequalities.end(),std::pair{e,f});
            if(role==0&&!proof)return;
            if(!proof&&std::binary_search(m.inequalities.begin(),m.inequalities.end(),std::pair{f,e}))return;
            auto& before=d[e];
            std::array<int,8> v{};
            int total=0,pos=0;
            for(int i=0;i<8;++i){v[i]=before[i]-after[i];total+=v[i];pos+=v[i]>=0;}
            std::sort(v.begin(),v.end());
            const int risk=total+4*(v[0]+v[1]);
            if(!proof&&(total<8*12||(role>=2&&(risk<=0||pos<6))))return;
            proposals.push_back({f,e,role>=2?risk:total,int(proof),v[1],pos});
        };
        int a=id[u],b=id[v];
        while(a!=b){
            if(dep[a]<dep[b])std::swap(a,b);
            offer(p_edge[a]);a=par[a];
        }
    }
    std::sort(proposals.begin(),proposals.end(),[](const R& a,const R& b){
      return std::tie(a.proof,a.s,a.low,a.positive,a.rem,a.add)>std::tie(b.proof,b.s,b.low,b.positive,b.rem,b.add);
    });
    // A queued proposal may become invalid after another exchange. Check the
    // current cut again before using it; the empirical comparison alone is
    // deliberately not called a proof.
    for(const auto& w:proposals){
        auto e=std::find(t.begin(),t.end(),w.rem);
        if(e==t.end()||std::find(t.begin(),t.end(),w.add)!=t.end())continue;
        std::vector<int> uf(n,-1);
        auto root=[&](int u){while(uf[u]>=0&&uf[uf[u]]>=0)u=uf[u]=uf[uf[u]];return uf[u]<0?u:uf[u];};
        auto join=[&](int u,int v){
            u=root(u);v=root(v);
            if(u==v)return;
            if(uf[u]>uf[v])std::swap(u,v);
            uf[u]+=uf[v];uf[v]=u;
        };
        for(int z:t)if(z!=w.rem)join(id[z/N],id[z%N]);
        if(root(id[w.add/N])==root(id[w.add%N])){++stats.cycles;continue;}
        if(w.proof)++stats.proved;
        else ++stats.estimated;
        *e=w.add;
    }
    for(int i=0;i<int(t.size());++i)tree[i]={t[i]/N,t[i]%N};
}
static void describe(const Model& m,const Panel& P,const std::vector<std::vector<int>>& g,
                     const std::vector<Edges>& old, const std::vector<Edges>& exp){
    if(old.empty())return;
    for(int role=0;role<3;++role){
        const std::string name=role==0?"proof-only":(role==1?"reuse-mean":"reuse-tail");
        auto t=old;
        Stats s;
        for(int j=0;j<m.m;++j)if(int(g[j].size())>m.limit)apply(m,g[j],t[j],P,exp[j],role,s);
        std::cout<<"MERGE "<<name<<' '<<m.n-m.m<<' '<<s.proved<<' '<<s.estimated<<' '<<s.considered<<' '<<s.cycles<<'\n';
        for(const auto& E:t)for(auto [a,b]:E)std::cout<<a<<' '<<b<<'\n';
    }
}
}
