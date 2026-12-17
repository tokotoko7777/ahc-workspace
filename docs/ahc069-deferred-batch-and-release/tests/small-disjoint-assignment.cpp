#pragma GCC optimize("O3")
#include "../library/small-disjoint-assignment.hpp"
#include <iostream>
#include <random>
using namespace small_disjoint;
int main(){
    std::mt19937 rng(712304513);
    constexpr int K=4;
    for(int i=0;i<3000;++i){
        const int groups=2+rng()%(K-1);
        std::array<std::vector<Option<K>>,K> input;
        std::array<std::vector<U>,K> masks;
        for(int h=0;h<groups;++h){
            const int n=rng()%9;
            for(int j=0;j<n;++j){
                U m=0;
                for(int z=0;z<1+int(rng()%4);++z)m|=1ull<<(rng()%(i%2?64:9));
                masks[h].push_back(m);
                input[h].push_back({-static_cast<long long>(j)*3,{}});
            }
        }
        for(int a=0;a<groups;++a)for(int b=0;b<groups;++b)
            for(int i=0;i<int(masks[a].size());++i)for(int j=0;j<int(masks[b].size());++j)
                if(masks[a][i]&masks[b][j])input[a][i].conflicts[b]|=1ull<<j;
        long long best=std::numeric_limits<long long>::lowest();
        const auto brute=[&](auto go,int h,U used,long long score)->void{
            if(h==groups){best=std::max(best,score);return;}
            for(int j=0;j<int(masks[h].size());++j)if(!(used&masks[h][j]))
                go(go,h+1,used|masks[h][j],score+input[h][j].reward);
        };
        brute(brute,0,0,0);
        const auto r=solve<K>(input,groups);
        assert(r.complete&&r.reward==best);
        if(r.found){
            U used=0;
            for(int h=0;h<groups;++h){
                auto m=masks[h].at(r.chosen[h]);assert(!(used&m));used|=m;
            }
        }else assert(best==std::numeric_limits<long long>::lowest());
    }
    // A blocker may have a legal zero-fee option different from its first shape.
    assert(full(64)==~U(0));std::cout<<"3000 exact one-per-list combinations against exhaustive enumeration\n";
}
