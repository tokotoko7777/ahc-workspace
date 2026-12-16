#pragma GCC optimize("O3")
#include "../library/grouped_conflict.hpp"
#include <random>
#include <iostream>
using namespace std;
using namespace ahc_grouped_conflict;
int main(){
    mt19937 rng(2984075);
    int64_t visited=0;
    for(int tc=0;tc<14000;++tc){
        int K=1+rng()%7;
        vector<uint32_t> groups(K);
        vector<Choice> a;
        for(int j=0;j<K;++j)for(int k=0,l=1+rng()%4;k<l;++k){
            groups[j]|=1u<<a.size();a.push_back({int(rng()%110),0});
        }
        for(int j=0;j<int(a.size());++j)for(int k=0;k<j;++k)if(rng()%4==0){
            a[j].incompatible|=1u<<k;a[k].incompatible|=1u<<j;
        }
        auto r=solve(a,groups,[]{return false;});
        int brute=0;
        auto go=[&](auto&& self,int g,uint32_t used,int score)->void{
            if(g==K){brute=max(brute,score);return;}
            self(self,g+1,used,score);
            for(auto b=groups[g];b;b&=b-1){
                int x=std::countr_zero(b);
                if(!(used&a[x].incompatible))self(self,g+1,used|1u<<x,score+a[x].weight);
            }
        };
        go(go,0,0,0);assert(brute==r.weight);
        for(auto b:r.used?groups:vector<uint32_t>{})assert(std::popcount(b&r.used)<=1);
        for(auto b=r.used;b;b&=b-1)assert(!(a[std::countr_zero(b)].incompatible&r.used));
        assert(r.complete);visited+=r.visited;
    }
    cout<<"14000 exact grouped selections, "<<visited<<" branch states\n";
}
