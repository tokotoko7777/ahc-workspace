#pragma GCC optimize("O3")
#include "fixed-core-mst.hpp"
#include <array>
#include <chrono>
#include <cmath>
#include <iostream>
#include <numeric>
#include <random>
#include <vector>
using K=fixed_core_mst::Kernel<int>;
using namespace std;
std::int64_t cpu(){
    timespec t{};int ok=clock_gettime(CLOCK_THREAD_CPUTIME_ID,&t);assert(ok==0);
    return INT64_C(1000000000)*t.tv_sec+t.tv_nsec;
}
struct Data{
    int c,b,n;
    std::vector<pair<int,int>> p;
    std::vector<K::Edge> E;
    std::vector<int> l,W;
    void build(bool geom,mt19937& gen){
        p.resize(n);l.resize(n);W.resize(n*n);
        iota(l.begin(),l.end(),0);shuffle(l.begin(),l.end(),gen);
        for(auto& [a,b]:p){a=gen()%500;b=gen()%500;}
        for(int i=0;i<n;++i)for(int j=i+1;j<n;++j){
            const int x=p[i].first-p[j].first,y=p[i].second-p[j].second;
            const int w=geom?int(sqrt(double(x*x+y*y))):int(gen()%51);
            W[i*n+j]=W[j*n+i]=w;E.push_back({i,j,w});
        }
        sort(E.begin(),E.end(),[&](auto a,auto b){
            auto key=[&](auto e){auto x=minmax(l[e.u],l[e.v]);return tuple(e.w,x.first,x.second);};
            return key(a)<key(b);
        });
    }
    auto full()const{
        vector<int> costs(1u<<b);int64_t scan=0;
        K::DSU d(n);
        for(unsigned s=0;s<costs.size();++s){
            d.clear();int left=c+popcount(s)-1,sum=0;
            for(auto [u,v,w]:E){
                if(!left)break;++scan;
                if(u>=c&&!(s>>(u-c)&1))continue;
                if(v>=c&&!(s>>(v-c)&1))continue;
                if(d.join(u,v)){sum+=w;--left;}
            }
            assert(left==0);costs[s]=sum;
        }
        return pair{costs,scan};
    }
    auto improved()const{
        auto k=K::make(l,c,[&](int u,int v){return W[u*n+v];},[]{return false;});
        assert(k);auto t=k->tables([]{return false;});assert(t.complete);
        vector<int> cost(t.value.begin(),t.value.end());
        return tuple{cost,t.scans,k->info};
    }
};
int main(){
    mt19937 r(42005);
    using clock=chrono::steady_clock;
    struct Shape{int c,b,trials;bool geom;};
    for(auto z:{Shape{6,10,12,true},Shape{24,10,12,true},Shape{80,11,8,true},Shape{36,11,8,false}}){
        vector<Data> a;
        for(int i=0;i<z.trials;++i){a.push_back({z.c,z.b,z.c+z.b});a.back().build(z.geom,r);}
        uint64_t checksum=0;
        long long scale[2]{},ns[2]{},core[3]{},w[2]{};
        for(int rep=0;rep<5;++rep)for(int j=0;j<2;++j){
            const int arm=(rep+j)&1;
            const auto t0=clock::now();const auto t=cpu();
            long long steps=0,mandatory=0,spk=0,cap=0;uint64_t proof=0;
            for(auto& v:a){
                vector<int> f;
                if(!arm){auto [z,n]=v.full();f=std::move(z);steps+=n;}
                else{auto [z,n,m]=v.improved();f=std::move(z);steps+=n;
                     mandatory+=m.fixed_edges;spk+=m.retained_spokes;cap+=m.original_spokes;}
                for(int q:f)proof=proof*UINT64_C(3885500140571)+q;
            }
            ns[arm]+=cpu()-t;w[arm]+=chrono::duration_cast<chrono::nanoseconds>(clock::now()-t0).count();
            if(rep==0&&!arm)checksum=proof;
            assert(proof==checksum);scale[arm]=steps;
            if(arm)core[0]=mandatory,core[1]=spk,core[2]=cap;
        }
        cout<<z.c<<' '<<z.b<<' '<<z.trials<<' '<<z.geom<<' '
         <<scale[0]<<' '<<scale[1]<<' '<<core[0]<<' '<<core[1]<<' '<<core[2]<<' '
         <<ns[0]/5<<' '<<ns[1]/5<<' '<<w[0]/5<<' '<<w[1]/5<<' '<<checksum<<'\n';
    }
}
