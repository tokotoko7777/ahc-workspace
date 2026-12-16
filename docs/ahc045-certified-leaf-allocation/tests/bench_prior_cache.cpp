#define AHC045_UNIT 1
#include "../src/match.cpp"
#include <ctime>
int main(){
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    Model m;
    if(!(std::cin>>m.n>>m.m>>m.budget>>m.limit>>m.width))return 1;
    m.sizes.resize(m.m);m.pos.resize(m.n);
    for(int& k:m.sizes)std::cin>>k;
    for(auto& p:m.pos)std::cin>>p.lx>>p.rx>>p.ly>>p.ry;
    m.measure();auto g=m.groups();std::vector<Edges> known(m.m);
    PriorRegroup reg(m);reg.refine(g);
    Boundary045 b(m,g,known,reg.w);
    const auto moves=b.catalog();
    auto prior=b.prior();
    auto reference=[&](auto fast){
        std::vector<int> values;values.reserve(16*(moves.size()+920));
        auto start=std::clock();
        Boundary045::Batch batch(m.n,prior);
        b.cached_bank=&batch;b.prior_memo={};
        for(int sz:{std::min(920,int(moves.size())),int(moves.size())})for(int i=0;i<sz;++i){
            auto [a,c]=b.replace(moves[i]);
            auto [aa,cc]=b.priorSide<fast>(batch,a,c,moves[i]);
            for(int k=0;k<(int)prior.size();++k){
                values.push_back(aa[k]);values.push_back(cc[k]);
            }
        }
        return std::tuple{double(std::clock()-start)/CLOCKS_PER_SEC,std::move(values),b.prior_memo.hit,b.prior_memo.miss};
    };
    int hit=0,miss=0;double t=0,f=0;
    for(int i=0;i<8;++i){
        using R=std::tuple<double,std::vector<int>,int,int>;
        R a,c;
        if(i%2==0){a=reference(std::false_type{});c=reference(std::true_type{});}
        else {c=reference(std::true_type{});a=reference(std::false_type{});}
        auto& [at,av,_,__]=a;auto& [ct,cv,h,k]=c;
        assert(av==cv);t+=at;f+=ct;hit+=h;miss+=k;
    }
    std::cout<<moves.size()<<' '<<hit<<' '<<miss<<' '<<t<<' '<<f<<'\n';
}
