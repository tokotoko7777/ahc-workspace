#define AHC045_UNIT
#include "candidate.cpp"
#include <random>

int main(){
    std::mt19937 r(8189525);
    const int k=160,nc=k+24,count=1800;
    Model m;m.n=nc;m.m=1;
    PriorRegroup p(m);
    std::vector<int>x(nc),y(nc),ids(k);
    for(int& v:x)v=r()%10000;
    for(int& v:y)v=r()%10000;
    for(int a=0;a<nc;++a)for(int b=0;b<a;++b)
        p.w[a*nc+b]=p.w[b*nc+a]=std::floor(std::hypot(x[a]-x[b],y[a]-y[b]));
    std::iota(ids.begin(),ids.end(),0);
    auto base=p.mst(ids);
    std::vector<std::pair<int,int>> operations(count);
    for(auto& [a,b]:operations){a=r()%k;b=k+r()%(nc-k);}
    auto elapsed=[&](auto routine){
        auto start=certified_mst::Clock::now();uint64_t hash=0;
        for(auto [a,b]:operations)hash=131131U*hash+static_cast<int>(routine(a,b).total);
        return std::pair{hash,std::chrono::duration<double>(certified_mst::Clock::now()-start).count()};
    };
    auto dense=[&](int u,int v){auto ins=ids;ins[u]=v;return p.mst(ins);};
    auto fast=[&](int u,int v){return p.removeThenInsert(ids,base,u,v);};
    auto [h1,t1]=elapsed(dense);auto [h2,t2]=elapsed(fast);
    auto [h3,t3]=elapsed(fast);auto [h4,t4]=elapsed(dense);
    assert(h1==h2&&h1==h3&&h1==h4);
    std::cout<<"fixed="<<count<<" hash="<<h1<<" dense_seconds="<<t1<<' '<<t4
        <<" exchange_seconds="<<t2<<' '<<t3<<'\n';
}
