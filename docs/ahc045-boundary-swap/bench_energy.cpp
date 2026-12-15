#define AHC045_UNIT
#include "research.cpp"
#include <random>
int main(){
    Model m;std::cin>>m.n>>m.m>>m.budget>>m.limit>>m.width;
    m.sizes.resize(m.m);for(auto& s:m.sizes)std::cin>>s;
    m.pos.resize(m.n);for(auto& x:m.pos)std::cin>>x.lx>>x.rx>>x.ly>>x.ry;
    m.measure();auto g=m.groups();std::vector<Edges> known(m.m);
    PriorRegroup p(m);p.matrix();
    Boundary045 test(m,g,known,p.w);
    auto panel=test.prior();
    Boundary045::Batch b(m.n,panel);
    std::vector<int> groups;
    for(int i=0;i<m.m;++i)if(g[i].size()<=size_t(m.limit))groups.push_back(i);
    if(groups.size()<2){std::cout<<"skip\n";return 0;}
    std::vector<std::vector<int>> work;
    std::mt19937 r(4500681);
    for(int j=0;j<3200;++j){
        int h=r()%groups.size(),k=r()%groups.size();
        if(h==k)continue;
        auto a=g[groups[h]],c=g[groups[k]];
        std::swap(a[r()%a.size()],c[r()%c.size()]);
        work.push_back(std::move(a));work.push_back(std::move(c));
    }
    int tiny=0;
    for(auto& a:work){
        assert(b.mst(a,false)==b.mst(a,true));
        tiny+=a.size()==2||a.size()==3;
    }
    uint64_t old=0,now=0;
    auto loop=[&](bool fast,uint64_t& nanos){
        uint64_t out=0;
        auto a=CutClock::now();
        for(auto& g:work){
            auto z=b.mst(g,fast);
            for(auto v:z)out=(out^uint64_t(v))*1099511628211ULL;
        }
        nanos+=std::chrono::duration_cast<std::chrono::nanoseconds>(CutClock::now()-a).count();
        return out;
    };
    uint64_t hs=0;
    for(int j=0;j<5;++j){
        uint64_t x,y;
        if(j%2){x=loop(false,old);y=loop(true,now);}else{y=loop(true,now);x=loop(false,old);}
        assert(x==y);hs+=x;
    }
    std::cout<<work.size()*5<<' '<<tiny*5<<' '<<old<<' '<<now<<' '<<hs<<'\n';
}
