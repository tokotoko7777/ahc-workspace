#include "bit_rank.hpp"
#include <cassert>
#include <iostream>
#include <limits>
#include <random>
#include <vector>
using UI=unsigned;
std::vector<UI> reference(std::uint64_t low,std::uint64_t high=0,bool wide=false){
    std::vector<UI> out;
    for(UI i=0;i<64;++i)if((low>>i)&1ULL)out.push_back(i);
    if(wide)for(UI i=0;i<64;++i)if((high>>i)&1ULL)out.push_back(i+64);
    return out;
}
UI want(const std::vector<UI>& ref,UI j,UI width){return j<ref.size()?ref[j]:width;}
static_assert(ahc::bit_count32(0x80000000U)==1,"signed boundary may not narrow");
static_assert(ahc::bit_count64(0x8000000000000000ULL)==1,"top bit");
static_assert(ahc::bit_count64(~std::uint64_t(0))==64,"full word");
int main(){
    long long checks=0;
    const unsigned bad=std::numeric_limits<unsigned>::max();
    for(UI raw=0;raw<65536;++raw){
        const auto a=std::uint32_t(raw)<<(raw%17);
        const auto b=std::uint64_t(raw)<<(raw%49);
        const auto A=reference(a),B=reference(b);
        assert(ahc::bit_count32(a)==A.size()&&ahc::bit_count64(b)==B.size());
        for(UI r=0;r<=A.size();++r){assert(ahc::bit_select32(a,r)==want(A,r,32));++checks;}
        for(UI r=0;r<=B.size();++r){assert(ahc::bit_select64(b,r)==want(B,r,64));++checks;}
    }
    for(UI i=0;i<128;++i){
        const auto a=i<64?(1ULL<<i):0ULL,b=i>=64?(1ULL<<(i-64)):0ULL;
        assert(ahc::bit_select128(a,b,0)==i&&ahc::bit_select128(a,b,1)==128);
        assert(ahc::bit_select128(a,b,bad)==128);
        if(i<64)assert(ahc::bit_select64(a,0)==i&&ahc::bit_select64(a,1)==64);
        if(i<32)assert(ahc::bit_select32(std::uint32_t(a),0)==i&&ahc::bit_select32(std::uint32_t(a),1)==32);
        checks+=3+(i<64)*2+(i<32)*2;
    }
    assert(ahc::bit_select32(0,0)==32&&ahc::bit_select32(0,bad)==32);
    assert(ahc::bit_select64(0,0)==64&&ahc::bit_select64(0,bad)==64);
    assert(ahc::bit_select128(0,0,0)==128&&ahc::bit_select128(0,0,bad)==128);
    assert(ahc::bit_select128(~0ULL,1,63)==63&&ahc::bit_select128(~0ULL,1,64)==64&&ahc::bit_select128(~0ULL,1,65)==128);
    assert(ahc::bit_select128(0,1ULL<<63,0)==127);
    checks+=10;
    std::mt19937_64 R(4994197);
    for(int i=0;i<500000;++i){
        auto a=R(),b=R();
        for(int n=0;n<i%4;++n)a&=R(),b&=R();
        if(i%31==0)a=0;
        if(i%37==0)b=0;
        const UI j=R()%135;
        const auto A=reference(a),AB=reference(a,b,true);
        const auto x=std::uint32_t(a);const auto X=reference(x);
        assert(ahc::bit_count32(x)==X.size()&&ahc::bit_count64(a)==A.size());
        assert(ahc::bit_select32(x,j)==want(X,j,32));
        assert(ahc::bit_select64(a,j)==want(A,j,64));
        assert(ahc::bit_select128(a,b,j)==want(AB,j,128));
        if(i%2==0)assert(ahc::bit_select128(a,b,0)==want(AB,0,128));
        checks+=3+(i%2==0);
    }
    std::cout<<"independent rank checks "<<checks<<", rank zero/empty/32-64-128 and invalid boundaries match\n";
}
