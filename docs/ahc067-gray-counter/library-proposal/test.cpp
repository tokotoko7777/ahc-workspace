#pragma GCC optimize("O3")
#include "gray-toggle-counter.hpp"
#include <cassert>
#include <iostream>
#include <numeric>
int main(){
    std::uint64_t n=0;
    for(int b=1;b<=16;++b){
        std::vector<std::uint64_t> count(b);
        auto h=[](std::uint64_t q){return q^(q>>1);};
        auto last=ahc::gray_path_total_toggles(b);
        for(std::uint64_t k=0;k<=last;++k){
            std::uint64_t legal=0;
            if(k)legal|=h(k)^h(k-1);
            if(k<last){auto toggle=h(k)^h(k+1);legal|=toggle;++count[std::countr_zero(toggle)];}
            assert(legal==ahc::gray_path_legal_toggles(h(k),b));
            ++n;
        }
        assert(ahc::gray_path_counts(b)==count);
        assert(h(last)==(std::uint64_t{1}<<(b-1)));
        assert(accumulate(count.begin(),count.end(),std::uint64_t{})==last);
    }
    std::cout<<n<<" exact Gray-path states checked\n";
}
