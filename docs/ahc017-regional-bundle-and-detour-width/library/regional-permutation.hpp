#pragma once
// Common cost matrix for whole-bundle relocation. Columns pick source bundles.
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdint>
#include <limits>
#include <numeric>
#include <utility>
namespace regional_permutation {
using I=long long;
constexpr I INF=std::numeric_limits<I>::max()/16;
template<int K> using Matrix=std::array<std::array<I,K>,K>;
template<int K> using Swap=std::array<int,K>;
template<int K> struct Objective{Swap<K> p;I val;};
template<int K> Swap<K> identity(){
    Swap<K> s{};std::iota(s.begin(),s.end(),0);return s;
}
template<int K> I cost(const Matrix<K>& v,const Swap<K>& s){
    I answer=0;
    for(int d=0;d<K;++d){const auto c=v[d][s[d]];if(c==INF)return INF;answer+=c;}
    return answer;
}
template<int K> Objective<K> exact(const Matrix<K>& v){
    static_assert(K<=6);
    auto a=identity<K>();
    Objective<K> best{a,cost<K>(v,a)};
    do{
        const auto c=cost<K>(v,a);
        if(c<best.val)best={a,c};
    }while(std::next_permutation(a.begin(),a.end()));
    return best;
}
template<int K> Objective<K> local_pair(const Matrix<K>& v,bool repeat){
    auto a=identity<K>();
    Objective<K> best{a,cost<K>(v,a)};
    for(;;){
        a=best.p;
        auto next=best;
        for(int i=0;i<K;++i)for(int j=i+1;j<K;++j){
            std::swap(a[i],a[j]);const auto c=cost<K>(v,a);
            if(c<next.val)next={a,c};
            std::swap(a[i],a[j]);
        }
        if(next.val>=best.val)return best;
        best=next;
        if(!repeat)return best;
    }
}
template<int K> int largest_cycle(const Swap<K>& p){
    int sizes=0;
    std::array<bool,K> seen{};
    for(int i=0;i<K;++i)if(!seen[i]){
        int t=i,k=0;
        do{assert(0<=t&&t<K);seen[t]=true;++k;t=p[t];}while(t!=i);
        sizes=std::max(sizes,k);
    }
    return sizes;
}
}
