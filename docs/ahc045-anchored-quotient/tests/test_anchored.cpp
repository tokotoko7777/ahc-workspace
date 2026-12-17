#include "../library/anchored_tree_recut.hpp"
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <numeric>
#include <random>
#include <set>
#include <vector>
using E=std::pair<int,int>;
static int rt(int* P,int x){return x==P[x]?x:P[x]=rt(P,P[x]);}
int main(){
    std::mt19937 gen(6135308);
    int ok=0,strict=0,both=0,fan=0,unsound=0;
    for(int rep=0;rep<40000;++rep){
        const int n=3+gen()%8;const unsigned all=(1U<<n)-1;
        int x[15],y[15],d[15][15],edge_w[15];
        for(int i=0;i<n;++i){x[i]=gen()%80;y[i]=gen()%80;}
        std::vector<std::tuple<int,int,int>> pool;
        for(int i=0;i<n;++i)for(int j=i+1;j<n;++j){
            const int a=x[i]-x[j],b=y[i]-y[j];
            d[j][i]=d[i][j]=int(std::sqrt(double(a*a+b*b)));
            pool.emplace_back(d[i][j],i,j);
        }
        std::sort(pool.begin(),pool.end());
        auto mst=[&](unsigned s,std::vector<E>* out=nullptr){
            int p[15];std::iota(p,p+15,0);
            int sum=0;
            for(auto [w,a,b]:pool)if((s>>a&s>>b&1U)&&rt(p,a)!=rt(p,b)){
                p[rt(p,a)]=rt(p,b);sum+=w;
                if(out)out->emplace_back(a,b);
            }
            return sum;
        };
        std::vector<E> T;const int whole=mst(all,&T);assert(T.size()+1==size_t(n));
        for(int j=0;j<n-1;++j)edge_w[j]=d[T[j].first][T[j].second];
        unsigned old=1+(gen()%(all-1)),A=0,B=0;
        if(gen()%2)A=old&-old;
        if(gen()%2){const unsigned s=all^old;B=s&-s;}
        if(gen()%5==0)A=old&(gen()&all);
        if(gen()%5==0)B=(all^old)&(gen()&all);
        unsigned keep=0;
        if(gen()%4==0)keep=gen()&((1U<<(n-1))-1);
        auto z=ahc_anchored_recut::choose(T,old,A,B,[&](int j){return edge_w[j];},keep);
        int found=0;int v=-1,gain=0;
        for(int i=0;i<n-1;++i){
            auto [a,b]=T[i];
            const bool cross=((old>>a^old>>b)&1U);if(keep>>i&1U)continue;
            int p[15];std::iota(p,p+15,0);
            for(int j=0;j<n-1;++j)if(i!=j){
                const auto [u,v]=T[j];p[rt(p,u)]=rt(p,v);
            }
            unsigned S=0;
            for(int j=0;j<n;++j)if(rt(p,j)==rt(p,0))S|=1U<<j;
            for(unsigned Z:{S,all^S})if(Z!=old&&(Z&A)==A&&!(Z&B)&&std::popcount(Z)==std::popcount(old)){
                int real=mst(old)+mst(all^old)+edge_w[i]-whole;
                assert(mst(Z)+mst(all^Z)==whole-edge_w[i]);
                if(!cross){unsound+=real<0;continue;}
                assert(real>=0);
                ++found;v=std::max(v,edge_w[i]);
                if(z.edge==i&&z.side==Z)gain=real+1;
            }
        }
        assert(bool(found)==(z.edge>=0));
        if(z.edge>=0){
            assert(v==edge_w[z.edge]&&gain>0);
            ++ok;strict+=gain>1;both+=(A&&B);fan+=std::popcount(old^z.side)>=4;
        }
    }
    assert(ok>500&&strict>500&&fan>10&&both>10&&unsound>0);
    std::cout<<"40000 exact cases; "<<ok<<" feasible, "<<strict<<" strict, "<<both
             <<" fixed on both sides, "<<fan<<" moved >=4, "<<unsound<<" false moves avoided\n";
}
