#pragma GCC optimize("O3")
#include <bits/stdc++.h>
#define main ahc069_base_main
#include "incumbent.cpp"
#undef main
#include "../library/earliest-window-coverage.hpp"

namespace timed_area {
struct State{
    Pro p;
    int id=0,now=0,end=0,size=0,value=0;
    bool read(){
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
        }
        std::cin>>p.observed_len>>p.observed_area>>p.observed_density;
        return bool(std::cin);
    }
};

static void write(const Region& r){
    std::cout<<r.orientation<<' '<<r.row<<' '<<r.col<<' '<<r.w<<' '<<r.h<<' '<<r.tail<<' '
              <<r.top<<' '<<r.right<<' '<<r.length<<'\n';
}
static Region load(){
    Region r;
    std::cin>>r.orientation>>r.row>>r.col>>r.w>>r.h>>r.tail>>r.top>>r.right>>r.length;
    assert(std::cin);
    return r;
}
static std::vector<int> known(const State& s){
    std::vector<int> z(50*50,s.now);
    for(int a=0;a<50;++a)for(int b=0;b<50;++b){
        const int p=a*50+b,u=s.p.owner[p];
        if(s.p.ponds[0][a]>>b&1u)z[p]=earliest_window::NEVER;
        else if(u>=0)z[p]=s.p.groups[u].end+1;
    }
    return z;
}
static std::array<Region,3> choose(State& s){
    auto& p=s.p;
    const auto first=p.find(s.size);assert(first.length);
    auto options=p.direct_set(s.size,first,Clock::time_point::max());
    std::array<Region,3> best{first,first,first};
    if(options.size()<2){
        std::cout<<"INFO "<<options.size()<<' '<<first.length<<'\n';return best;
    }
    const int len=s.end-s.now,until=std::min(s.end+1,s.now+6600);
    const std::array<Pro::Views,3> v{p.view(p.will_be_free(s.now)),p.view(p.will_be_free(s.now+std::min(1800,len/3))),
                                    p.view(p.will_be_free(s.now+std::min(6600,2*len/3)))};
    const auto release=known(s);
    std::array<std::vector<int>,4> before,cover;
    for(int j=0;j<4;++j){
        const int d=Pro::sides[j];
        before[j]=earliest_window::anchors(release,50,d);
        cover[j]=earliest_window::coverage(before[j],50,d);
    }
    const double scope=.50+.5*std::clamp(len/8600.,0.,1.);
    const double by[4]={.48,.85,1.22,1.35};
    std::array<double,3> value{1e20,1e20,1e20};
    for(auto q:options){
        assert(q.length==first.length);
        const double h=.016*p.compact_contact(q);
        std::array<double,3> x{p.expected_loss(v,q,p.groups[s.id],s.now)-h,-h,-h};
        for(int i=0;i<4;++i){
            const int d=Pro::sides[i],w=50-d+1;
            auto next=before[i];
            const auto clip=p.overlap_mask(q,d);
            for(int r=0;r<w;++r)for(U b=clip[r];b;b&=b-1){
                const int c=std::countr_zero(b);
                assert(c<w);auto& z=next[r*w+c];z=std::max(z,s.end+1);
            }
            const auto nc=earliest_window::coverage(next,50,d);
            auto f=[&](const auto& base,const auto& after){
                const auto [start,loss]=earliest_window::opportunity(base,after,s.now,until);
                const double a=double(loss)/(start+9.*(until-s.now));
                return scope*by[i]*(a+.50*a*a);
            };
            x[1]+=f(before[i],next);
            x[2]+=f(cover[i],nc);
        }
        for(int a=0;a<3;++a)if(x[a]<value[a]){value[a]=x[a];best[a]=q;}
    }
    std::cout<<"INFO "<<options.size()<<' '<<first.length<<'\n';
    return best;
}

std::array<long long,5> replay(const State& s,Region start,const std::vector<std::array<int,5>>& future){
    Pro p=s.p;
    const auto add=[&](int id,const Region& r){
        auto& q=p.groups[id];
        q.cells=p.cells(r);q.worst=r.length;
        for(int x:q.cells)assert(!(p.blocked[0][x/50]>>(x%50)&1ULL));
        assert(int(q.cells.size())==q.size);p.occupy(q.cells,id);p.ends.push({q.end,id});
        return p.exact(q,q.worst);
    };
    p.reserve(s.id,s.now,s.end,s.size,s.value,false); // update known history for every arm
    const auto award=add(s.id,start);
    long long sum=0,prefix=0;int got=0,got8=0;
    for(int t=0;t<int(future.size());++t){
        auto [id,now,end,size,value]=future[t];
        assert(id==s.id+t+1&&now>s.now);
        while(!p.ends.empty()&&p.ends.top().first<now){
            const int j=p.ends.top().second;p.ends.pop();
            p.occupy(p.groups[j].cells,-1);p.groups[j].cells.clear();
        }
        p.groups[id]={end,size,value,0,{}};
        if(!p.reserve(id,now,end,size,value,false)){
            auto region=p.find(size);
            if(region.length){sum+=add(id,region);++got;}
        }
        if(t==7){prefix=sum;got8=got;}
    }
    return {award,prefix,sum,got8,got};
}
}
int main(int argc,char** argv){
    using namespace timed_area;
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    State s;
    if(!s.read())return 1;
    if(argc<2){
        auto r=choose(s);
        for(auto q:r)write(q);
    }else{
        std::array<Region,3> selected;
        for(auto& r:selected)r=load();
        int t;std::cin>>t;assert(t==24);
        std::vector<std::array<int,5>> future(t);
        for(auto& x:future)for(auto& y:x)std::cin>>y;
        assert(std::cin);
        for(auto r:selected){
            const auto score=replay(s,r,future);
            for(auto w:score)std::cout<<w<<' ';
            std::cout<<'\n';
        }
    }
}
