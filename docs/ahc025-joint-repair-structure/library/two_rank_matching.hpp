#pragma once
// https://github.com/tokotoko7777/ahc-workspace
#include <array>
#include <cassert>
// A bitset must offer .low, .high, .cut(), .contains(), .one() and .each().
// ge[a] represents a >= b; strict[a] removes equal items in either direction.
namespace ahc_two_rank {
template<class Bitset,int N=100> struct Index{
    std::array<Bitset,N> strict{},higher{};
    const std::array<Bitset,N>* weak=nullptr;
    void build(const std::array<Bitset,N>& ge,int n){
        weak=&ge;strict.fill(Bitset{});higher.fill(Bitset{});
        for(int a=0;a<n;++a)ge[a].each([&](int b){
            if(!ge[b].contains(Bitset::one(a))){strict[a].add(b);higher[b].add(a);}
        });
    }
    static bool any(Bitset a,Bitset b){return (a.low&b.low)||(a.high&b.high);}
    int infer(Bitset x,Bitset y,int nx,int ny)const{
        assert(weak&&nx>=1&&nx<=2&&ny>=1&&ny<=2);
        int a[2],b[2],i=0,j=0;
        x.each([&](int v){a[i++]=v;});y.each([&](int v){b[j++]=v;});
        if(ny==1&&any(higher[b[0]],x))return 1;
        if(nx==1&&any(higher[a[0]],y))return -1;
        if(nx==2&&ny==2){
            const auto& u=strict[a[0]]; const auto& v=strict[a[1]];
            if(any(u,y)&&any(v,y)&&(u|v).contains(y))return 1;
            const auto& p=strict[b[0]]; const auto& q=strict[b[1]];
            if(any(p,x)&&any(q,x)&&(p|q).contains(x))return -1;
        }
        if(nx==1&&ny==1&&(*weak)[a[0]].contains(y)&&(*weak)[b[0]].contains(x))return 0;
        return 2;
    }
};
}
