#pragma GCC optimize("O3")
#include "../proposal/fixed_pair_count.hpp"
#include <iostream>
#include <random>
int main(){
    using namespace ahc045_pair;
    std::mt19937 gen(0x4516);
    int total=0;
    for(int t=0;t<12000;++t){
        int n=gen()%9,p=gen()%(n/2+1);
        std::vector<I> price(n*n);
        std::vector<std::pair<int,int>> all;
        for(int a=0;a<n;++a)for(int b=a+1;b<n;++b){
            price[a*n+b]=int(gen()%27)-13;all.emplace_back(a,b);
        }
        I opt=1LL<<60;
        auto brute=[&](auto& z,int last,int used,int k,I v)->void{
            if(!k){opt=std::min(opt,v);return;}
            for(int i=last;i<(int)all.size();++i){
                auto [a,b]=all[i];int mask=(1<<a)|(1<<b);
                if(!(used&mask))z(z,i+1,used|mask,k-1,v+price[a*n+b]);
            }
        };
        brute(brute,0,0,p,0);
        const auto r=min_pairs(n,p,price);
        assert(opt==r.cost&&(int)r.pairs.size()==p);
        int take=0;I v=0;
        for(auto [a,b]:r.pairs){
            int mask=(1<<a)|(1<<b);assert((take&mask)==0&&a<b);
            take|=mask;v+=price[a*n+b];
        }
        assert(v==r.cost);++total;
    }
    std::cout<<total<<" exact edge-set enumeration comparisons\n";
}
