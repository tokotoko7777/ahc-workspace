#pragma GCC optimize("O3")
#include "fixed-core-mst.hpp"
#include <iostream>
#include <random>
using namespace std;
using K=fixed_core_mst::Kernel<int>;
int main(){
    mt19937 rng(18295);
    int total=0,compression=0,stops=0,trees=0,spokes=0;
    for(int it=0;it<3500;++it){
        int c=1+rng()%19,b=rng()%9,n=c+b;
        vector<int> labels(n),W(n*n);iota(labels.begin(),labels.end(),-n);
        shuffle(labels.begin(),labels.end(),rng);
        for(int u=0;u<n;++u)for(int v=u+1;v<n;++v)
            W[v*n+u]=W[u*n+v]=rng()%(1+it%40);
        auto w=[&](int a,int b){return W[a*n+b];};
        auto maybe=K::make(labels,c,w,[]{return false;});assert(maybe);
        const auto& k=*maybe;
        auto tab=k.tables([]{return false;});
        assert(tab.complete&&int(tab.value.size())==(1<<b));
        int count=0,stop=it%13;
        auto partial=k.tables([&]{return count++>=stop;});
        assert(partial.value.size()<=tab.value.size());
        if(!partial.complete)++stops;
        compression+=k.info.fixed_edges;spokes+=k.info.original_spokes-k.info.retained_spokes;
        for(unsigned S=0;S<(1u<<b);++S){
            const auto x=k.retrieve(tab,S),y=k.slow(S);
            vector<K::Edge> edges;
            auto included=[&](int a){return a<c||(S>>(a-c)&1u);};
            for(int u=0;u<n;++u)for(int v=u+1;v<n;++v)
                if(included(u)&&included(v))edges.push_back({u,v,w(u,v)});
            sort(edges.begin(),edges.end(),[&](auto a,auto b){return k.earlier(a,b);});
            K::DSU DS(n);
            vector<tuple<int,int,int>> ans;
            int cost=0;
            for(auto e:edges)if(DS.join(e.u,e.v)){ans.emplace_back(e.u,e.v,e.w);cost+=e.w;}
            auto simple=[](const vector<K::Edge>& q){
                vector<tuple<int,int,int>> z;
                for(auto e:q)z.emplace_back(e.u,e.v,e.w);return z;
            };
            assert(x.value==cost&&y.value==cost&&simple(x.edges)==ans&&simple(y.edges)==ans);
            if(S<partial.value.size())assert(partial.value[S]==cost&&simple(k.retrieve(partial,S).edges)==ans);
            ++trees;
        }
        if(n>1){labels[1]=labels[0];assert(!K::make(labels,c,w,[]{return false;}));}
        ++total;
    }
    cout<<total<<" kernels "<<trees<<" exact subset MST edge identities, "<<compression<<" mandatory cores, "
        <<spokes<<" safe spoke exclusions, "<<stops<<" partial tables\n";
}
