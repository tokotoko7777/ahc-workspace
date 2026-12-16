#pragma GCC optimize("O3")
#include "../proposal/optional_weight_matching.hpp"
#include <iostream>
#include <random>
using namespace ahc045_match;
int main(){
    using I=std::int64_t;
    std::mt19937 rng(0x4591);
    int sum=0;
    for(int t=0;t<24000;++t) {
        int nl=rng()%9,nr=rng()%9;
        std::vector<Edge> e;
        std::vector<std::vector<I>> w(nl,std::vector<I>(nr));
        for(int i=0;i<nl;++i)for(int j=0;j<nr;++j)if(rng()%5<1+t%4){
            int tries=1+(rng()%5==0);
            while(tries--){
                I v=I(rng()%20)-7;
                if(t%17==0)v*=1'000'000'000'003LL;
                e.push_back({i,j,v});w[i][j]=std::max(w[i][j],v);
            }
        }
        std::shuffle(e.begin(),e.end(),rng);
        std::vector<I> dp(1<<nr),next;
        for(int i=0;i<nl;++i){
            next=dp;
            for(int mask=0;mask<(1<<nr);++mask)for(int j=0;j<nr;++j)if(!(mask>>j&1)&&w[i][j]>0)
                next[mask|1<<j]=std::max(next[mask|1<<j],dp[mask]+w[i][j]);
            dp.swap(next);
        }
        I expected=*std::max_element(dp.begin(),dp.end());
        for(bool component:{false,true}){
            std::vector<int> l(nl),r(nr);
            I got=0;
            for(int i:solve(nl,nr,e,component)){
                auto [x,y,v]=e.at(i);
                assert(!l[x]++&&!r[y]++&&v>0);
                got+=v;
            }
            assert(got==expected);
            ++sum;
        }
    }
    std::cout<<sum<<" exact DP comparisons\n";
}
