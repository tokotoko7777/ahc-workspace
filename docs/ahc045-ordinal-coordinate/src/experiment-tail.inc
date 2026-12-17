#include "../library/conditional-ordinal-coordinate.hpp"
namespace axis_experiment045{
using P=std::array<int,2>;
using Panel=std::vector<std::vector<P>>;
void feed(Model& model,const std::vector<int>& v,const Edges& E){
    const int k=v.size();
    std::vector<std::vector<std::pair<int,int>>> g(k);
    for(auto [a,b]:E){
        const int i=std::find(v.begin(),v.end(),a)-v.begin(),
                  j=std::find(v.begin(),v.end(),b)-v.begin(),d=model.edge(a,b);
        assert(i<k&&j<k);
        g[i].emplace_back(j,d);g[j].emplace_back(i,d);
        model.hit[d]=1;
    }
    for(int u=0;u<k;++u){
        std::vector<int> path;
        auto rec=[&](auto self,int x,int y)->void{
            if(x>u&&path.size()>1)for(int f:path)model.inequalities.emplace_back(model.edge(v[u],v[x]),f);
            for(auto [r,id]:g[x])if(r!=y){path.push_back(id);self(self,r,x);path.pop_back();}
        };
        rec(rec,u,-1);
    }
}
static Edges tree(const Panel& x,const std::vector<int>& group){
    const int n=group.size();
    std::vector<int> key(n,1<<28),parent(n,-1);
    std::vector<char> used(n,0);
    key[0]=0;
    Edges roads;
    auto weight=[&](int a,int b){
        int sum=0;
        for(auto& w:x){
            const int dx=w[a][0]-w[b][0],dy=w[a][1]-w[b][1];
            sum+=ahc045_axis::isqrt(ahc045_axis::sq(dx)+ahc045_axis::sq(dy));
        }
        return sum;
    };
    for(int i=0;i<n;++i){
        int pos=-1;
        for(int j=0;j<n;++j)if(!used[j]&&(pos<0||std::pair(key[j],group[j])<std::pair(key[pos],group[pos])))pos=j;
        used[pos]=1;
        if(i)roads.emplace_back(parent[pos],group[pos]);
        for(int j=0;j<n;++j)if(!used[j]){
            const int c=weight(group[pos],group[j]);
            if(std::pair(c,group[pos])<std::pair(key[j],parent[j])){key[j]=c;parent[j]=group[pos];}
        }
    }
    return roads;
}
static void output(std::string label,const Panel& state,const std::vector<std::vector<int>>& group,const ahc045_axis::AxisModel& mod) {
    std::cout<<"MODE "<<label<<' '<<state.size()<<'\n';
    std::uint64_t bad=0,loss=0;
    for(const auto& pa:state){
        for(int i=0;i<int(pa.size());++i) std::cout<<pa[i][0]<<' '<<pa[i][1]<<'\n';
        auto [a,b]=mod.loss(pa);
        bad+=a;loss+=b;
    }
    Edges plan;
    for(const auto& row:group)if(row.size()>1){
        auto set=tree(state,row);
        for(auto ab:set)plan.push_back(ab);
    }
    std::cout<<"ROADS "<<plan.size()<<' '<<bad<<' '<<loss<<'\n';
    for(auto [u,v]:plan)std::cout<<u<<' '<<v<<'\n';
}
}
int main(){
    using namespace axis_experiment045;
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    Model m;
    if(!(std::cin>>m.n>>m.m>>m.budget>>m.limit>>m.width))return 1;
    m.sizes.resize(m.m);m.pos.resize(m.n);
    std::vector<ahc045_axis::BoundingBox> bounds(m.n);
    for(int& v:m.sizes)std::cin>>v;
    for(int D=0;D<m.n;++D){
        auto& p=m.pos[D];std::cin>>p.lx>>p.rx>>p.ly>>p.ry;
        bounds[D]={{p.lx,p.ly},{p.rx,p.ry}};
    }
    m.measure();
    int got;std::cin>>got;
    for(int z=0;z<got;++z){
        int k;std::cin>>k;
        assert(2<=k&&k<=m.limit);
        std::vector<int> a(k);
        Edges b(k-1);
        for(auto& v:a)std::cin>>v;
        for(auto& [u,v]:b)std::cin>>u>>v;
        feed(m,a,b);
    }
    std::sort(m.inequalities.begin(),m.inequalities.end());
    m.inequalities.erase(std::unique(m.inequalities.begin(),m.inequalities.end()),m.inequalities.end());
    auto group=std::vector<std::vector<int>>(m.m);
    for(int i=0;i<m.m;++i){group[i].resize(m.sizes[i]);for(auto& v:group[i])std::cin>>v;}
    assert(std::cin);
    if(m.inequalities.empty())return 3;
    ahc045_axis::AxisModel kernel(bounds,m.inequalities);
    int moves=1600;
    if(const char* s=getenv("AHC045_AXIS_MOVES"))moves=std::stoi(s);
    Panel base,extended;
    latent(m,&base);
    latent_long(m,&extended);
    if(base.size()!=8||extended.size()!=8)return 4;
    output("base",base,group,kernel);
    output("extra-gradient",extended,group,kernel);
    for(bool efficient:{false,true}){
        Panel variant=base;
        ahc045_axis::AxisStats sum;
        for(int i=0;i<int(variant.size());++i){
            const auto stats=kernel.repair(variant[i],moves,4,901232917u+i*1612617u,efficient);
            sum.tries+=stats.tries;sum.candidate+=stats.candidate;sum.accepted+=stats.accepted;
            sum.rejected_active+=stats.rejected_active;sum.scanned_ineq+=stats.scanned_ineq;sum.local_lengths+=stats.local_lengths;
            sum.singleton+=stats.singleton;sum.before_bad+=stats.before_bad;sum.after_bad+=stats.after_bad;
            sum.before_loss+=stats.before_loss;sum.after_loss+=stats.after_loss;
        }
        const std::string mode=efficient?"axis":"reject";
        std::cerr<<"STEPS "<<mode<<' '<<sum.tries<<' '<<sum.candidate<<' '<<sum.accepted<<' '
                 <<sum.rejected_active<<' '<<sum.scanned_ineq<<' '<<sum.local_lengths<<' '
                 <<sum.singleton<<' '<<sum.before_bad<<' '<<sum.after_bad<<' '<<sum.before_loss<<' '<<sum.after_loss<<'\n';
        output(mode,variant,group,kernel);
    }
    std::cerr<<"INPUT "<<got<<' '<<kernel.edge_count()<<' '<<kernel.comparison_count()<<'\n';
}
