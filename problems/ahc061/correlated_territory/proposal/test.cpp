#pragma GCC optimize("O3")
#include "static-mask-max.hpp"
#include <cassert>
#include <iostream>
#include <random>
using ahc_proposal::StaticMaskMax;
template<int N,int Group>
void test(std::mt19937& rng){
    using B=StaticMaskMax<N,int,Group>;
    for(int k=0;k<200;++k){
        B b;std::array<int,N> v;
        for(auto& x:v)x=int(rng()%20)-12;
        b.reset(v);
        for(int t=0;t<100;++t){
            typename B::Mask q=0,w=0;
            int m=-1;
            for(int i=0;i<N;++i)if(rng()%(t+1)==0){
                q|=B::bit(i);
                if(m<0||v[i]>v[m])m=i,w=0;
                if(v[i]==v[m])w|=B::bit(i);
            }
            auto ans=b.max_equal(q);
            assert(ans.all_ties==w);
            if(m<0)assert(ans.index==-1);
            else assert(ans.index>=0&&v[ans.index]==v[m]&&(w&B::bit(ans.index)));
        }
        assert(b.max_equal(0).index==-1);
    }
}
int main(){
    std::mt19937 rand(616060);
    test<10,3>(rand);test<64,8>(rand);test<100,8>(rand);test<128,13>(rand);
    StaticMaskMax<5,int,2> b; b.reset({8,7,7,3,2});
    assert(b.max_equal(22).all_ties==6);
    std::cout<<"mask_max_queries=80001 empty_checks=800 sizes=10,64,100,128\n";
}
