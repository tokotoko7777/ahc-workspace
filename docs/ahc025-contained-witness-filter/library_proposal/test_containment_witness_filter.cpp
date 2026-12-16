#pragma GCC optimize("O3")
#include "containment_witness_filter.hpp"
#include <array>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <random>
struct Witness{std::uint64_t left,right;int sign;};
bool subset(std::uint64_t big,std::uint64_t small){return (small&~big)==0;}
int prove(std::span<const Witness> a,std::uint64_t x,std::uint64_t y){
    for(const auto p:a){
        if(p.sign>=0&&subset(x,p.left)&&subset(p.right,y))return p.sign||x!=p.left||y!=p.right?1:0;
        if(p.sign<=0&&subset(x,p.right)&&subset(p.left,y))return p.sign||x!=p.right||y!=p.left?1:0;
        if(p.sign>=0&&subset(y,p.left)&&subset(p.right,x))return p.sign||y!=p.left||x!=p.right?-1:0;
        if(p.sign<=0&&subset(y,p.right)&&subset(p.left,x))return p.sign||y!=p.right||x!=p.left?-1:0;
    }
    return 2;
}
int main(){
    std::mt19937_64 mt(70553065);
    auto mask=[&]{return mt()&((1ull<<16)-1);};
    int yes=0,removed=0,equal=0;
    for(int r=0;r<45000;++r){
        std::array<Witness,12> rows{},filtered{};
        for(auto& u:rows){
            u.left=mask();u.right=mask()&~u.left;u.sign=int(mt()%3)-1;
        }
        auto A=mask(),B=mask()&~A;
        const auto n=ahc::proof::collect_containment_witnesses<Witness>(
            rows,A,B,filtered,subset,[](auto u){return u.sign;},[](auto u){return u.left;},[](auto u){return u.right;});
        removed+=12-n;
        for(int j=0;j<20;++j){
            auto a=mask()&A,b=mask()&B;
            const int full=prove(rows,a,b),fresh=prove(std::span<const Witness>(filtered).first(n),a,b);
            assert(full==fresh);++equal;yes+=full!=2;
        }
    }
    std::cout<<equal<<" filtered/full matches, "<<yes<<" earlier proofs, "<<removed<<" impossible witnesses removed\n";
}
