#pragma GCC optimize("O3")
#include "distinct_small_assignment.hpp"
#include <algorithm>
#include <iostream>
#include <random>
#include <vector>
int main(){
    using V=ahc::AllowedAssignment;
    std::mt19937 rng(4409209);
    int feasible=0,infeasible=0;
    for(int p=0;p<64000;++p){
        const int n=rng()%5;
        std::array<std::vector<V>,4> opts;
        std::array<std::span<const V>,4> rows;
        for(int i=0;i<n;++i){
            const int z=rng()%7;
            for(int j=0;j<z;++j)opts[i].push_back({int(rng()%7),int(rng()%17)-8});
            rows[i]=opts[i];
        }
        auto got=ahc::distinct_small_assignment<4>(std::span(rows).first(n));
        std::array<int,4> b{},last{};
        long long best=1LL<<49;
        auto query=[&](auto self,int i)->void{
            if(i==n){
                std::array<int,7> cap{};long long sum=0;
                for(int v=0;v<n;++v){
                    V x=opts[v][b[v]];if(++cap[x.resource]>1)return;sum+=x.cost;
                }
                if(sum<best)best=sum,last=b;return;
            }
            for(unsigned k=0;k<opts[i].size();++k){b[i]=k;self(self,i+1);}
        };
        query(query,0);
        assert(bool(got)==(best<(1LL<<49)));
        if(got){assert(got->total==best);for(int i=0;i<n;++i)assert(got->resource[i]==opts[i][last[i]].resource);++feasible;}
        else ++infeasible;
    }
    const V a[]={{63,-4}},b[]={{63,9},{2,11}};
    const std::span<const V> rows[]={a,b};
    const auto z=ahc::distinct_small_assignment<2>(rows);
    assert(z&&z->total==7&&z->resource[0]==63&&z->resource[1]==2);
    std::cout<<"64000 independent exhaustive comparisons: "<<feasible<<" feasible, "<<infeasible<<" infeasible\n";
}
