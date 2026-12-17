#pragma GCC optimize("O3")
#include "../library/bounded-edge-budget-shortest-path.hpp"
#include <iostream>
#include <random>
#include <bit>
int main(){
    using namespace bounded_shortest;
    std::mt19937 rng(17713234);
    const unsigned inf=1000000000;
    long long compared=0;
    for(int t=0;t<420;++t){
        const int n=3+rng()%6;
        std::vector<std::vector<Edge>> g(n);
        struct Trail{int a,b,w,k;};
        std::vector<Trail> a;
        int opened=0;
        for(int i=0;i<n;++i)for(int j=i+1;j<n;++j)if(rng()%2){
            const int w=1+rng()%18,k=(opened<7&&rng()%2)?opened++:-1;
            a.push_back({i,j,w,k});
            g[i].push_back({j,w,int(k>=0)});g[j].push_back({i,w,int(k>=0)});
        }
        std::vector<std::vector<unsigned>> truth(4,std::vector<unsigned>(n*n,inf));
        for(unsigned h=0;h<(1U<<opened);++h){
            const int count=std::popcount(h);
            if(count>3)continue;
            std::vector<unsigned> f(n*n,inf);
            for(int i=0;i<n;++i)f[i*n+i]=0;
            for(auto [u,v,w,k]:a)if(k<0||(h>>k&1u))f[n*u+v]=f[n*v+u]=w;
            for(int j=0;j<n;++j)for(int i=0;i<n;++i)for(int k=0;k<n;++k)
                f[i*n+k]=std::min(f[i*n+k],f[i*n+j]+f[j*n+k]);
            for(int b=count;b<=3;++b)for(int i=0;i<n*n;++i)truth[b][i]=std::min(truth[b][i],f[i]);
        }
        for(int i=0;i<n;++i){
            const auto q=layers(g,i,1,3);
            for(int block=0;block<=3;++block)for(int j=0;j<n;++j){
                assert(q[n*block+j]==truth[block][i*n+j]);++compared;
            }
        }
    }
    std::cout<<compared<<" source-target-budget distances against explicitly restored subsets and Floyd\n";
}
