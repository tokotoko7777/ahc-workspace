#define AHC045_UNIT
#define IR_MODE 1
#define IR_FIXED 1
#define IR_REGIONS 280
#define IR_WARM_MOVES 2800
#include "incumbent.cpp"
#include "../library/conditional-ordinal-coordinate.hpp"
namespace wire045 {
using Point=std::array<int,2>;
using G=std::vector<std::vector<int>>;
void observe(Model& m,EarlyObservation045& old){
    int Q;std::cin>>Q;assert(0<=Q&&Q<=m.budget);
    old.used=Q;old.seen.assign(m.n,0);
    for(int z=0;z<Q;++z){
        int k;std::cin>>k;assert(2<=k&&k<=m.limit);
        std::vector<int> q(k);
        for(int& x:q){std::cin>>x;assert(0<=x&&x<m.n);++old.seen[x];}
        std::vector<std::array<int,2>> e(k-1);
        std::array<std::vector<std::pair<int,int>>,15> g;
        for(auto& a:e){
            std::cin>>a[0]>>a[1];
            int u=std::find(q.begin(),q.end(),a[0])-q.begin();
            int v=std::find(q.begin(),q.end(),a[1])-q.begin();
            assert(u<k&&v<k);
            const int id=m.edge(a[0],a[1]);
            g[u].emplace_back(v,id);g[v].emplace_back(u,id);
            m.hit[id]=1;
        }
        for(int u=0;u<k;++u){
            std::vector<int> p;
            auto rec=[&](auto self,int v,int parent)->void{
                if(v>u&&p.size()>1)for(int w:p)m.inequalities.emplace_back(m.edge(q[u],q[v]),w);
                for(auto [j,f]:g[v])if(j!=parent){p.push_back(f);self(self,j,v);p.pop_back();}
            };
            rec(rec,u,-1);
        }
    }
    std::sort(m.inequalities.begin(),m.inequalities.end());
    m.inequalities.erase(std::unique(m.inequalities.begin(),m.inequalities.end()),m.inequalities.end());
    latent(m,&old.panel);
    assert(old.panel.size()==8);
}
G fixed_groups(Model& m){
    G g(m.m);
    for(int h=0;h<m.m;++h){g[h].resize(m.sizes[h]);for(int& u:g[h])std::cin>>u;}
    assert(std::cin);
    return g;
}
void solve(Model& m,EarlyObservation045& early,const std::vector<ahc045_axis::BoundingBox>& box,
           const G& groups,bool repart,bool conditioned){
    PriorRegroup engine(m);
    G g=groups;
    if(conditioned){
        EarlyObservation045 repl=early;
        ahc045_axis::AxisModel family(box,m.inequalities);
        for(int i=0;i<8;++i)family.repair(repl.panel[i],1600,4,901232917u+i*1612617u,true);
        if(repart)engine.refine(g,&repl);
        else engine.matrix(&repl);
    }else{
        if(repart)engine.refine(g,&early);
        else engine.matrix(&early);
    }
    std::cout<<"ARM "<<(conditioned?"conditional":"common")<<"\n";
    for(auto& c:g){
        for(auto v:c)std::cout<<v<<' ';std::cout<<"\n";
        auto r=engine.mst(c);
        for(auto x:r.edges)std::cout<<x.a<<' '<<x.b<<"\n";
    }
}
}
int main(int argc,char** argv){
    using namespace wire045;
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    const bool repart=argc>=2&&std::string(argv[1])=="regroup";
    Model m{.stop=certified_mst::Clock::now()+std::chrono::seconds(18)};
    if(!(std::cin>>m.n>>m.m>>m.budget>>m.limit>>m.width))return 1;
    m.sizes.resize(m.m);m.pos.resize(m.n);
    std::vector<ahc045_axis::BoundingBox> box(m.n);
    for(auto& s:m.sizes)std::cin>>s;
    for(int i=0;i<m.n;++i){
        auto& a=m.pos[i];std::cin>>a.lx>>a.rx>>a.ly>>a.ry;
        box[i]={{a.lx,a.ly},{a.rx,a.ry}};
    }
    m.measure();
    if(argc>=2&&std::string(argv[1])=="coarse"){
        auto g=m.groups();
        for(const auto& row:g){for(auto u:row)std::cout<<u<<' ';std::cout<<'\n';}
        int k;std::cin>>k;
        std::vector<int> hits(m.n,0);G all;
        auto begin=certified_mst::Clock::now();
        iq045::plan<4>(m,g,m.budget,hits,begin,m.stop,[&](const auto& w){all.push_back(w);});
        assert(int(all.size())>=k);
        std::cout<<all.size()-k<<'\n';
        for(int z=k;z<int(all.size());++z){for(auto u:all[z])std::cout<<u<<' ';std::cout<<'\n';}
        return 0;
    }
    EarlyObservation045 shared;
    observe(m,shared);
    const auto g=repart?m.groups():fixed_groups(m);
    solve(m,shared,box,g,repart,false);
    solve(m,shared,box,g,repart,true);
}
