#include "library/batch-dot4.hpp"
#include <bit>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <random>
template<std::size_t N>
void verify(std::mt19937& rng) {
    auto number=[&]{
        return std::ldexp(double(int(rng()%2001)-1000),int(rng()%101)-50);
    };
    for(int j=0;j<200;++j){
        typename ahc::BatchDot4<N>::Left lhs;
        for(auto& r:lhs) for(auto& x:r) x=number();
        const ahc::BatchDot4<N> bank(lhs);
        for(int k=0;k<20;++k){
            typename ahc::BatchDot4<N>::Row rhs;
            typename ahc::BatchDot4<N>::Result bias;
            for(auto& x:rhs) x=number();
            for(auto& x:bias) x=number();
            auto expected=bias;
            for(int a=0;a<4;++a)
                for(std::size_t i=0;i<N;++i) expected[a]+=lhs[a][i]*rhs[i];
            const auto actual=bank.dot(rhs,bias);
            for(int a=0;a<4;++a)
                assert(std::bit_cast<std::uint64_t>(expected[a])==std::bit_cast<std::uint64_t>(actual[a]));
        }
    }
}
int main(){
    std::mt19937 rng(76351);
    verify<1>(rng); verify<3>(rng); verify<128>(rng); verify<400>(rng);
    std::cout<<"16000 four-way dot products match bit-for-bit\n";
}
