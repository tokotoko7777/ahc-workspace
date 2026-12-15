#pragma GCC optimize("O3")
#include "partial_lower_bound.hpp"
#include <algorithm>
#include <cassert>
#include <iostream>
#include <numeric>
#include <random>
#include <vector>
int main(){
    std::mt19937 rng(1702616);
    int stages=0,reject=0,ties=0;
    for(int q=0;q<25000;++q){
        const int n=1+rng()%48;
        std::vector<int> lower(n),exact(n),order(n);
        ahc::PartialLowerBound<> v;
        std::iota(order.begin(),order.end(),0);
        for(int i=0;i<n;++i){
            exact[i]=int(rng()%171)-85;
            lower[i]=exact[i]-int(rng()%73);
            v.add(lower[i]);
        }
        std::shuffle(order.begin(),order.end(),rng);
        int total=std::accumulate(exact.begin(),exact.end(),0);
        for(int i:order){
            if(v.above(0)){assert(total>0);++reject;}
            v.resolve(lower[i],exact[i]);++stages;
        }
        assert(v.value==total);
        if(total==0){assert(!v.above(0));++ties;}
    }
    std::cout<<stages<<" prefix steps, "<<reject<<" certified worsening prefixes, "<<ties<<" entire-tie values preserved.\n";
}
