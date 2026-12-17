#include "pair_partition.hpp"
#include <cassert>
#include <random>
#include <iostream>
int main(){
    using P=ahc::pair_partition<3>;
    std::mt19937 rng(887961);
    for(int it=0;it<25000;it++){
        P::Table c;
        for(auto& v:c)for(auto& a:v)a=rng()%3==0?P::impossible:int(rng()%65)-32;
        long long best=P::impossible;int n=100;
        for(int i:P::masks)for(int j:P::masks)if(!(i&j)){
            std::array<int,3> q{i,j,63^(i|j)};
            const auto score=P::value(c,q);
            if(score==P::impossible)continue;
            int m=0;
            for(int b=0;b<3;b++)m+=std::popcount(unsigned(q[b]&~(3<<(2*b))));
            if(score<best||(score==best&&m<n)){best=score;n=m;}
        }
        const auto a=P::solve(c);
        assert(a.value==best);
        if(best!=P::impossible){
            assert(P::value(c,a.masks)==a.value);
            assert(a.masks[0]+a.masks[1]+a.masks[2]==63);
            assert((a.masks[0]|a.masks[1]|a.masks[2])==63);
            int k=0;for(int b=0;b<3;b++)k+=std::popcount(unsigned(a.masks[b]&~(3<<(2*b))));
            assert(k==n);
        }
    }
    std::cout<<"25000 exact (signed costs, blocked cells, ties)\n";
}
