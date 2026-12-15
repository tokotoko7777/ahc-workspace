#include "serial_binary_fit.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <random>
int main(){
    using A=std::array<double,6>;
    std::mt19937 rng(851459);
    double error=0.;
    for(int s=0;s<2500;++s){
        int k=1+rng()%14;
        std::vector<A> a(k);
        for(auto& r:a)for(auto& p:r)p=double(rng()%1001)/1000.;
        A g{};for(auto& h:g)h=(double(rng()%2001)-1000.)/713.;
        SerialBinaryFit<6> tool(a);
        auto [lo,hi]=tool.extrema(g);
        double l=1e9,h=-1e9;
        const auto value=[&](int i,int j,int u,int v){
            double z=0;for(int c=0;c<6;++c)z+=g[c]*(u?1-a[i][c]:a[i][c])*(v?1-a[j][c]:a[j][c]);return z;
        };
        for(int i=0;i<k;++i)for(int j=0;j<k;++j)for(int z=0;z<4;++z){
            auto q=value(i,j,z&1,z&2);l=std::min(l,q);h=std::max(h,q);
        }
        error=std::max({error,std::abs(l-lo.value),std::abs(h-hi.value),
                std::abs(lo.value-value(lo.a,lo.b,lo.invert_a,lo.invert_b)),
                std::abs(hi.value-value(hi.a,hi.b,hi.invert_a,hi.invert_b))});
    }
    assert(error<1e-11);
    std::cout<<"2500 signed-gradient fixtures, brute ordered oriented pairs: max error "<<error<<'\n';
}
