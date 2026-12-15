#pragma GCC optimize("O3")
#include "scattered-cycle-shift.hpp"
#include <algorithm>
#include <array>
#include <cassert>
#include <iostream>
#include <numeric>
#include <random>
int main(){
    std::mt19937 r(65121511);
    std::array<int,400> x,y,inv,idx,buf;
    std::iota(x.begin(),x.end(),0);
    std::iota(inv.begin(),inv.end(),0);
    std::iota(idx.begin(),idx.end(),0);
    for(int rep=0;rep<12000;++rep){
        std::shuffle(idx.begin(),idx.end(),r);
        int n=2+r()%399,d=int(r()%2001)-1000;
        y=x;
        for(int i=0;i<n;++i)y[idx[(i+d%n+n)%n]]=x[idx[i]];
        int observed=0;
        ahc::rotate_scattered_cycle_by(x,std::span<const int>(idx.data(),n),
            d,std::span<int>(buf),[&](int p,int v){inv[v]=p;++observed;});
        assert(observed==(d%n?n:0)&&x==y);
        for(int p=0;p<400;++p)assert(inv[y[p]]==p);
    }
    std::cout<<"12000 exact signed scatter-shift/inverse-index comparisons\n";
}
