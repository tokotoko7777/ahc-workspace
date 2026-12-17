#pragma GCC optimize("O3")
#include <bits/stdc++.h>
#define main ahc069_old_entry
#include "incumbent.cpp"
#undef main
#include "../library/lease-opportunity.hpp"

struct State{
    Pro p;int id=0,now=0,end=0,size=0,value=0;
    std::vector<lease_opportunity::Past> history;
    std::vector<lease_opportunity::Lease> cache;
    bool take(){
        if(!p.ready())return false;
        int unused1,unused2,k;long long orig;
        if(!(std::cin>>id>>now>>end>>size>>value>>unused1>>unused2>>orig>>k))return false;
        p.groups[id]={end,size,value,0,{}};
        for(int m=0;m<k;++m){
            int u,t,s,v,l;std::cin>>u>>t>>s>>v>>l;
            assert(0<=u&&u<id&&t>now&&l>0);
            auto& g=p.groups[u];g={t,s,v,l,{}};
            for(int j=0;j<s;++j){
                int a,b;std::cin>>a>>b;assert(0<=a&&a<50&&0<=b&&b<50);
                assert(!(p.blocked[0][a]>>b&1ULL));g.cells.push_back(a*50+b);
            }
            p.occupy(g.cells,u);p.ends.push({t,u});
            cache.push_back({t-now,s});
        }
        std::cin>>p.observed_len>>p.observed_area>>p.observed_density;
        int h;std::cin>>h;assert(h==id);
        double lengths=0,areas=0,sum=0;
        for(int i=0;i<h;++i){
            int j,t,T,s,V;std::cin>>j>>t>>T>>s>>V;assert(j==i&&t<now&&t<T);
            double d=V/(double(s)*(T-t));
            lengths+=T-t;areas+=s;sum+=std::min(4.,d);
            history.push_back({T-t,s,d});
        }
        assert(std::abs(sum-p.observed_density)<1e-7&&lengths==p.observed_len&&areas==p.observed_area);
        return bool(std::cin);
    }
};
static std::array<long long,5> replay(const State& s,Region site,bool accept,const std::vector<std::array<int,5>>& future){
    Pro p=s.p;
    const auto add=[&](int id,const Region& r){
        auto& q=p.groups[id];
        q.cells=p.cells(r);q.worst=r.length;
        for(int x:q.cells)assert(!(p.blocked[0][x/50]>>(x%50)&1ULL));
        assert(int(q.cells.size())==q.size);p.occupy(q.cells,id);p.ends.push({q.end,id});
        return p.exact(q,q.worst);
    };
    p.reserve(s.id,s.now,s.end,s.size,s.value,false);
    long long current=accept?add(s.id,site):0,rest=0,early=0;
    int got=0,saved=0;
    for(int j=0;j<int(future.size());++j){
        auto [id,t,T,P,V]=future[j];
        assert(id==s.id+j+1&&t>s.now);
        while(!p.ends.empty()&&p.ends.top().first<t){
            auto [e,u]=p.ends.top();p.ends.pop();
            p.occupy(p.groups[u].cells,-1);p.groups[u].cells.clear();
        }
        if(!p.reserve(id,t,T,P,V,false)){
            auto r=p.find(P);
            if(r.length){p.groups[id]={T,P,V,0,{}};rest+=add(id,r);++got;}
        }
        if(j==31){early=rest;saved=got;}
    }
    return {current,early,rest,saved,got};
}
int main(int argc,char** argv){
    using namespace lease_opportunity;
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    State s;
    if(!s.take())return 1;
    auto site=s.p.find(s.size);
    if(!site.length){std::cout<<"SKIP\n";return 0;}
    if(argc==1){
        // Pure prediction stage: future test rows are not available.
        std::array<double,5> gate{};
        auto p=s.p,q=s.p;
        const bool decline=p.reserve(s.id,s.now,s.end,s.size,s.value,false);
        const bool previous=q.reserve(s.id,s.now,s.end,s.size,s.value,true);
        gate[0]=p.last_cutoff;gate[1]=q.last_cutoff;
        const int duration=s.end-s.now;
        const double rate=std::clamp((s.id+20.)/(s.now+2000.),.007,.014);
        const double setup=.94*s.p.observed_density/s.id;
        const double density=double(s.value)/(s.size*double(duration));
        gate[2]=setup*old_proxy_exact(s.size,duration,s.p.capacity,s.cache,s.p.observed_area/s.id,s.p.observed_len/s.id,rate);
        gate[3]=setup*empirical_displacement(s.size,duration,s.p.capacity,s.cache,s.history,rate,0.);
        gate[4]=setup*empirical_displacement(s.size,duration,s.p.capacity,s.cache,s.history,rate,density);
        assert(decline==(density<gate[0])&&previous==(density<gate[1]));
        std::cout<<std::setprecision(17);
        std::cout<<s.p.exact(s.p.groups[s.id],site.length)<<' '<<s.p.free<<' '<<density;
        for(double g:gate)std::cout<<' '<<g<<' '<<(density>=g);
        std::cout<<'\n';
    }else{
        int n;std::cin>>n;assert(n==96);
        std::vector<std::array<int,5>> future(n);
        for(auto& row:future)for(int& a:row)std::cin>>a;
        assert(std::cin);
        for(int a=0;a<2;++a){
            auto answer=replay(s,site,a,future);
            for(long long t:answer)std::cout<<t<<' ';
            std::cout<<'\n';
        }
    }
}
