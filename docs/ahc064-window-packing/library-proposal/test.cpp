#pragma GCC optimize("O3")
#include "noncrossing-clique-grid.hpp"
#include <bit>
#include <cassert>
#include <iostream>
#include <random>
#include <utility>
#include <vector>
int main() {
    std::mt19937 rng(6403098);
    for(int k=0;k<3500;++k){
        std::array<std::array<int,5>,4> count{};
        std::vector<std::pair<int,int>> m;
        for(int n=rng()%14;n>0;--n){int i=rng()%4,j=rng()%5;++count[i][j];m.emplace_back(i,j);}
        int want=0;
        for(unsigned s=0;s<(1U<<m.size());++s){
            const int p=std::popcount(s);if(p<=want)continue;
            bool ok=true;
            for(auto a=s;a;a&=a-1)for(auto b=a&(a-1);b;b&=b-1){
                auto [i,j]=m[std::countr_zero(a)];
                auto [x,y]=m[std::countr_zero(b)];
                if((i-x)*(j-y)>0)ok=false;
            }
            if(ok)want=p;
        }
        assert(want==ahc::noncrossing_clique_grid(count));
    }
    std::cout<<"3500 exhaustive noncrossing-clique matches\n";
}
