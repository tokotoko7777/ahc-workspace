#include "bit_rank.hpp"
#include <iostream>
int main(){
    const std::uint64_t a=(1ULL<<63)|(1ULL<<5);
    const std::uint64_t b=1;
    std::cout<<ahc::bit_count64(a)<<' '
        <<ahc::bit_select128(a,b,0)<<' '<<ahc::bit_select128(a,b,1)<<' '
        <<ahc::bit_select128(a,b,2)<<' '<<ahc::bit_select128(a,b,3)<<'\n';
}
