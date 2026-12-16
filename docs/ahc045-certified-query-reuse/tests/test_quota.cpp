#pragma GCC optimize("O3")
#include "../proposal/activation_quota_matching.hpp"
#include <iostream>
#include <random>
using namespace ahc045_quota;
int main(){
    std::mt19937 r(0x452712);
    for(int i=0;i<26000;++i){
        const int n=r()%9,m=r()%9,K=r()%(m+1);
        std::vector<Edge> es;
        std::vector<unsigned char> tier(m);
        std::vector<std::vector<I>> w(n,std::vector<I>(m));
        unsigned limited=0;
        for(int b=0;b<m;++b) if(r()%2){tier[b]=1;limited|=1U<<b;}
        for(int a=0;a<n;++a)for(int b=0;b<m;++b)if(r()%4!=0){
            const int repeats=1+(r()%6==0);
            for(int z=0;z<repeats;++z){
                I v=int(r()%20)-5;
                if(i%9==0)v*=10000000007LL;
                w[a][b]=std::max(w[a][b],v);
                es.push_back({a,b,v});
            }
        }
        std::vector<I> dp(1<<m),next;
        for(int a=0;a<n;++a){
            next=dp;
            for(int mask=0;mask<(1<<m);++mask)for(int b=0;b<m;++b)
              if(!(mask>>b&1)&&__builtin_popcount((mask|(1<<b))&limited)<=K&&w[a][b]>0)
                next[mask|1<<b]=std::max(next[mask|1<<b],dp[mask]+w[a][b]);
            dp.swap(next);
        }
        auto best=*std::max_element(dp.begin(),dp.end());
        std::shuffle(es.begin(),es.end(),r);
        auto chosen=match(n,m,es,tier,K);
        std::vector<int> used(n+m);I got=0;int charge=0;
        for(int j:chosen){
            auto [a,b,s]=es.at(j);assert(!used[a]++&&!used[n+b]++&&s>0);
            got+=s;charge+=tier[b];
        }
        assert(got==best&&charge<=K);
    }
    std::cout<<"26,000 exact quota DP comparisons\n";
}
