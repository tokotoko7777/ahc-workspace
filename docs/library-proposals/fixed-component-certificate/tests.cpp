#include "fixed_component_certificate.hpp"
#include <array>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <random>

template<class Bits,int N>
struct Grid {
    static constexpr Bits DOMAIN=(Bits{1}<<(N*N))-Bits{1};
    static constexpr Bits bit(int p){return Bits{1}<<p;}
    static Bits grow(Bits x){
        Bits result=0;
        for(int a=0;a<N*N;++a)if(bit(a)&x){
            const int i=a/N,j=a%N;
            if(i)result|=bit(a-N);if(i<N-1)result|=bit(a+N);
            if(j)result|=bit(a-1);if(j<N-1)result|=bit(a+1);
        }
        return result;
    }
    static Bits component(Bits open,int source){
        Bits q=bit(source);
        if((q&open)==0)return 0;
        for(;;){
            Bits next=q|(grow(q)&open);
            if(next==q)return q;
            q=next;
        }
    }
};
int main(){
    using G=Grid<std::uint32_t,3>;
    using C=ahc::fixed_component_certificate<std::uint32_t>;
    std::array<std::array<std::uint32_t,9>,512> c{};
    for(std::uint32_t s=0;s<512;++s)for(int a=0;a<9;++a)c[s][a]=G::component(s,a);
    long long comparisons=0,hits=0;
    for(std::uint32_t pre=0;pre<512;++pre)for(int a=0;a<9;++a){
        std::uint32_t old=c[pre][a];if(old==0)continue;
        C snap=C::record(old,G::grow(old),G::DOMAIN);
        for(std::uint32_t post=0;post<512;++post)for(int b=0;b<9;++b){
            bool identity=c[post][b]==old;
            auto x=snap.reachable(post,G::bit(b));
            assert(bool(x)==identity&&(!x||*x==old));
            if(x){
                const auto f=G::bit((a+b+1)%9);
                assert(*snap.adjacent_moves(post,G::bit(b),f)==((old|G::grow(old))&~f));
            }
            ++comparisons;hits+=identity;
        }
    }
    using Z=Grid<__uint128_t,10>;
    using L=ahc::fixed_component_certificate<__uint128_t>;
    auto lead=Z::bit(62)|Z::bit(63)|Z::bit(64)|Z::bit(74);
    auto l=L::record(lead,Z::grow(lead),Z::DOMAIN);
    assert(l.applies(lead|Z::bit(0),Z::bit(74)));
    assert(!l.applies(lead|Z::bit(0),Z::bit(0)));
    assert(!l.applies(lead|Z::bit(75),Z::bit(63)));
    assert(!l.applies(lead^Z::bit(63),Z::bit(64)));
    assert(!l.applies(lead,Z::bit(63)|Z::bit(64)));
    L empty;
    assert(!empty.applies(lead,Z::bit(63)));
    std::cout<<"exhaustive 3x3 comparisons "<<comparisons<<" hits "<<hits
             <<" boundary-change/64-bit seam/invalid roots passed\n";
}
