#pragma GCC optimize("O3")
#include <bit>
#include "tiny_partition_plan.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
#include <random>
int main(){
    constexpr int n=4,states=1<<n;
    using Row=std::array<std::optional<std::int64_t>,states>;
    std::mt19937 rng(206276418);
    int valid=0,invalid=0,same=0;
    for(int i=0;i<38000;++i){
        const int d=1+rng()%5;
        std::vector<Row> xx(d);
        for(auto& row:xx)for(auto& v:row)if(rng()%3)v=int(rng()%29)-14;
        auto result=ahc::tiny_partition_plan<n>(xx);
        std::int64_t exact_best=1000000;
        std::vector<unsigned> bags(d);
        auto enumerate=[&](auto self,int v)->void{
            if(v==n){
                std::int64_t sum=0;
                for(int j=0;j<d;++j){
                    const auto z=xx[j][bags[j]];
                    if(!z)return;
                    sum+=*z;
                }
                exact_best=std::min(exact_best,sum);return;
            }
            for(int j=0;j<d;++j){
                bags[j]|=1u<<v;self(self,v+1);bags[j]^=1u<<v;
            }
        };
        enumerate(enumerate,0);
        assert(bool(result)==(exact_best!=1000000));
        if(!result){++invalid;continue;}
        assert(result->total==exact_best);
        for(int j=0;j<n;++j){
            int dest=result->destination[j];assert(0<=dest&&dest<d);
            bags[dest]|=1u<<j;
        }
        std::int64_t sum=0;
        for(int j=0;j<d;++j){assert(xx[j][bags[j]]);sum+=*xx[j][bags[j]];}
        for(int j=0;j<d;++j)if(std::popcount(bags[j])>1){++same;break;}
        assert(sum==exact_best);++valid;
    }
    std::cout<<38000<<" exhaustive partition comparisons, "<<valid<<" feasible, "<<invalid<<" infeasible, "
             <<same<<" winners share a resource\n";
}
