#pragma GCC optimize("O3")
#define AHC045_UNIT
#include "incumbent.cpp"
#include "../library/ordinal-transitive-reduction.hpp"
#include <random>
namespace {
bool test(){
    std::mt19937 rng(45014721);
    for(int iter=0;iter<512;++iter){
        const int n=1+rng()%60;
        std::vector<int> order(n);std::iota(order.begin(),order.end(),0);std::shuffle(order.begin(),order.end(),rng);
        std::vector<std::pair<int,int>> input;
        for(int u=0;u<n;++u)for(int v=u+1;v<n;++v)if(rng()%5==0)
            input.emplace_back(order[v],order[u]);
        auto closure=[&](const std::vector<std::pair<int,int>>& e){
            std::vector<std::uint64_t> r(n,0);
            for(auto [v,u]:e)r[u]|=std::uint64_t{1}<<v;
            for(int u=0;u<n;++u)for(int v=0;v<n;++v)
                if(r[v]>>u&1u)r[v]|=r[u];
            return r;
        };
        auto solved=ordinal_reduction::reduce(n,input);
        assert(solved.acyclic&&closure(input)==closure(solved.keep));
        if(!solved.keep.empty()){
            auto c=closure(input);
            std::vector<std::pair<int,int>> copy=solved.keep;
            for(int j=0;j<int(copy.size());++j){
                auto e=copy[j];copy.erase(copy.begin()+j);
                assert(closure(copy)!=c);
                copy.insert(copy.begin()+j,e);
            }
        }
    }
    assert(!ordinal_reduction::reduce(3,{{0,1},{1,2},{2,0}}).acyclic);
    std::cout<<"512 original/reduced all-pairs closures and minimum-arc checks match; cycles rejected\n";
    return true;
}
}
int main(int argc,char** argv){
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    if(argc==2&&std::string(argv[1])=="test")return !test();
    Model m{.stop=certified_mst::Clock::now()+std::chrono::seconds(18)};
    if(!(std::cin>>m.n>>m.m>>m.budget>>m.limit>>m.width))return 1;
    m.sizes.resize(m.m);m.pos.resize(m.n);
    for(int& s:m.sizes)std::cin>>s;
    for(auto& p:m.pos)std::cin>>p.lx>>p.rx>>p.ly>>p.ry;
    m.measure();
    if(argc==2&&std::string(argv[1])=="plan"){
        auto g=m.groups();int marked=0;
        for(int s:m.sizes)if(2<=s&&s<=m.limit)marked+=s;
        const bool scope=marked*2>=m.n||m.limit>=7;
        std::vector<int> seen(m.n);
        std::vector<std::vector<int>> Q;
        auto t=certified_mst::Clock::now();
        if(scope)iq045::plan<IQ_PLAN>(m,g,iq045::budget(m),seen,t,m.stop,[&](const auto& w){Q.push_back(w);});
        std::cout<<Q.size()<<'\n';
        for(auto& s:Q){std::cout<<s.size();for(int u:s)std::cout<<' '<<u;std::cout<<'\n';}
        return 0;
    }
    int Q;std::cin>>Q;assert(3<=Q&&Q<=m.budget);
    for(int z=0;z<Q;++z){
        int k;std::cin>>k;assert(2<=k&&k<=m.limit);
        std::vector<int> ids(k);
        for(int& u:ids)std::cin>>u;
        std::vector<std::vector<std::pair<int,int>>> g(k);
        for(int i=1;i<k;++i){
            int u,v;std::cin>>u>>v;
            const int a=std::find(ids.begin(),ids.end(),u)-ids.begin(),
                      b=std::find(ids.begin(),ids.end(),v)-ids.begin(),e=m.edge(u,v);
            assert(a<k&&b<k);
            g[a].emplace_back(b,e);g[b].emplace_back(a,e);
        }
        for(int u=0;u<k;++u){
            std::vector<int> route;
            auto go=[&](auto self,int v,int p)->void{
                if(v>u&&route.size()>1)for(int e:route)m.inequalities.emplace_back(m.edge(ids[u],ids[v]),e);
                for(auto [w,e]:g[v])if(w!=p){route.push_back(e);self(self,w,v);route.pop_back();}
            };
            go(go,u,-1);
        }
    }
    auto& old=m.inequalities;
    std::sort(old.begin(),old.end());old.erase(std::unique(old.begin(),old.end()),old.end());
    auto small=ordinal_reduction::reduce(m.n*m.n,old);
    assert(small.acyclic);
    std::cout<<old.size()<<' '<<small.keep.size()<<' '<<small.vertices<<' '<<small.word_ors<<'\n';
}
