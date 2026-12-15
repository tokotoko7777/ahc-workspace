#include "packed_nibble_stack.hpp"
#include <cassert>
#include <iostream>
#include <random>
#include <vector>

using namespace ahc::nibble_stack;
Word pack(const std::vector<unsigned>& x){
    Word k=0;for(std::size_t i=0;i<x.size();++i)k|=Word(x[i])<<(4*i);return k;
}
int main(){
    static_assert(height(0)==0);
    static_assert(reverse(0,0)==0);
    static_assert(reverse(0x12345678u,8)==0x87654321u);
    static_assert(move_reversed(0x1234u,0x56u,1)==std::pair<Word,Word>{4u,0x32156u});
    std::mt19937 r(52204);
    for(int t=0;t<200000;++t){
        unsigned n=1+r()%8,k=r()%n,c=r()%(9-n+k);
        std::vector<unsigned> a(n),b(c);
        for(auto &v:a)v=1+r()%15;
        for(auto &v:b)v=1+r()%15;
        const auto x=move_reversed(pack(a),pack(b),k);
        for(std::size_t j=a.size();j-->k;)b.push_back(a[j]);
        a.resize(k);
        assert(x.first==pack(a)&&x.second==pack(b));
    }
    std::cout<<"200000 packed suffix moves identical to vector reference\n";
}
