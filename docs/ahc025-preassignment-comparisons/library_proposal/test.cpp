#include "binary_partition_compare.hpp"
#include <array>
#include <cassert>
#include <iostream>
#include <random>
struct Mask {
    unsigned b;
    Mask cut(Mask x)const{return {b&~x.b};}
    Mask operator|(Mask x)const{return {b|x.b};}
};
long long g(Mask x,const std::array<int,15>& w){
    long long z=0;
    for(int i=0;i<15;++i)if(x.b>>i&1)z+=w[i];
    return z;
}
int main(){
    std::mt19937 r(439369);
    for(int t=0;t<300000;++t){
        Mask H{0},L{0},U{0};std::array<int,15>w;
        for(int i=0;i<15;++i){
            (r()%3==0?H:r()%2?L:U).b|=1u<<i;
            w[i]=1+r()%100001;
        }
        Mask S{unsigned(r()&U.b)},T{unsigned(r()&U.b)};
        auto cs=ahc::balance::two_bin_squared_contrasts(H,L,U,S,T);
        for(auto p:cs)assert(!(p[0].b&p[1].b));
        auto e=[&](Mask s){
            const auto a=g(H|s,w),b=g(L|U.cut(s),w);
            return a*a+b*b;
        };
        assert(e(S)-e(T)==2*(g(cs[0][0],w)-g(cs[0][1],w))*(g(cs[1][0],w)-g(cs[1][1],w)));
    }
    std::cout<<"300000 binary partition contrast cross-checks\n";
}
