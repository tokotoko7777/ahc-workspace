#include "rectangular_assignment.hpp"
#include <algorithm>
#include <bit>
#include <iostream>
#include <random>
using I=long long;
using R=RectangularAssignment<I>;
I exact(int n,int m,int dead,const std::vector<I>& w){
    auto inf=R::forbidden;std::vector<I> dp(1<<m,inf);dp[dead]=0;
    I best=inf;
    for(int mask=dead;mask<int(dp.size());++mask)if(dp[mask]<inf){
        auto i=std::popcount(unsigned(mask^dead));
        if(i==n){best=std::min(best,dp[mask]);continue;}
        for(int j=0;j<m;++j)if(!(mask&(1<<j))&&w[i*m+j]<inf){
            const auto next=mask|(1<<j);
            dp[next]=std::min(dp[next],dp[mask]+w[i*m+j]);
        }
    }
    return best;
}
int main(){
    std::mt19937 rng(893799);int checks=0;
    R tiny(2,3,{4,1,5,2,0,R::forbidden});
    auto t=tiny.solve();assert(t&&tiny.total(*t)==3);
    int rm=1;auto t2=tiny.without(*t,std::span(&rm,1));assert(t2&&tiny.total(*t2)==7&&tiny.total(*t)==3);
    for(int z=0;z<1800;++z){
        int n=rng()%8,m=n+rng()%(11-n);std::vector<I> w(n*m,R::forbidden);
        for(auto& x:w)if(rng()%4)x=I(rng()%201)-100;
        R model(n,m,w);
        auto q=model.solve();auto expect=exact(n,m,0,w);
        assert(bool(q)==(expect<R::forbidden));
        if(!q)continue;
        assert(model.total(*q)==expect);
        int mask=0;
        for(int step=0;step<4;++step){
            std::vector<int> cols;int b=mask;
            for(int j=0;j<m;++j)if(!(mask>>j&1)&&rng()%4==0)b|=1<<j,cols.push_back(j);
            auto x=model.without(*q,cols);auto goal=exact(n,m,b,w);
            assert(bool(x)==(goal<R::forbidden));assert(model.total(*q)==expect);
            if(x){q=std::move(x);assert(model.total(*q)==goal);mask=b;expect=goal;}
            ++checks;
        }
    }
    std::cout<<"Random rectangular values and exclusions, brute subset DP, "<<checks<<" successive retirement attempts passed\n";
}
