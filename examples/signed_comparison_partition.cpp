// Minimal API example for a two-way signed partition, n<=64.
// The weights and sums below stand in for the comparison service.
#include <iostream>
#include <cstdint>
#include <bit>
#include <algorithm>
#include "../library/signed-comparison-partition.hpp"
struct Bits{
    uint64_t x=0;
    explicit operator bool()const{return x!=0;}
    auto operator<=>(const Bits&)const=default;
    Bits operator|(Bits a)const{return {x|a.x};}
    Bits cut(Bits a)const{return {x&~a.x};}
};
int main(){
    constexpr int value[]={8,7,6,5,4};int remaining=64;
    std::vector<SignedPiece<Bits>> input;
    for(unsigned i=0;i<5;++i)input.push_back({Bits{1ull<<i},Bits{}});
    auto mass=[&](Bits b){int n=0;for(auto x=b.x;x;x&=x-1)n+=value[std::countr_zero(x)];return n;};
    auto ask=[&](Bits a,Bits b){
        assert(a&&b&&a==a.cut(b)&&remaining>0);--remaining;
        int t=mass(a)-mass(b);return (t>0)-(t<0);
    };
    SignedPartition<Bits,decltype(ask)> search(ask,remaining);
    auto p=search.run(input,3,6);
    assert(mass(p.pos)==15&&mass(p.neg)==15);
    std::cout<<mass(p.pos)<<" / "<<mass(p.neg)<<'\n';
}
