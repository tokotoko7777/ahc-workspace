#pragma once
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdint>
#include <numeric>
namespace multiset_walk {
// Enumerate weight frequencies once, not permutations of labeled cards.
// Supports exactly n cards with lower weight 1 and maximum supported width.
inline std::uint64_t binom(int n,int k) {
    if(k<0||k>n)return 0;
    k=std::min(k,n-k);
    std::uint64_t z=1;
    for(int i=1;i<=k;++i)z=z*(n-i+1)/i;
    return z;
}
struct Counter {
    static constexpr int D=42;
    std::uint64_t choose[D][13]{};
    Counter(){
        for(int i=0;i<D;++i){
            choose[i][0]=1;
            for(int j=1;j<=std::min(i,12);++j)
                choose[i][j]=choose[i-1][j]+choose[i-1][j-1];
        }
    }
    std::uint64_t ways(int n,int w)const{
        assert(n>=2&&w>=2&&w<=13&&n+w-3<D);
        return choose[n+w-3][w-1];
    }
    void decode(int n,int w,std::uint64_t rank,int* output)const{
        assert(rank<ways(n,w));
        const int slots=n+w-3; // n-2 stars, w-1 separators
        int z=0;
        output[z++]=1;
        int j=0,k=w-1;
        for(int x=1;x<=w;++x){
            if(!k){while(j<slots)output[z++]=x,++j;break;}
            auto ways=choose[slots-j-1][k-1];
            while(rank>=ways){rank-=ways;output[z++]=x;++j;ways=choose[slots-j-1][k-1];}
            ++j;--k;
        }
        output[z++]=w;
        assert(z==n);
    }
};
struct Walk {
    std::uint64_t rank=0,step=0,used=0,limit=0;
    void reset(std::uint64_t size,std::uint64_t a,std::uint64_t d){
        assert(size>0);
        limit=size;rank=a%size;step=(d%size)|1;
        while(std::gcd(step,size)!=1)step+=2;
        step%=size;used=0;
    }
    bool empty()const{return used==limit;}
    std::uint64_t next(){
        assert(!empty());
        auto r=rank;rank+=step;if(rank>=limit)rank-=limit;++used;
        return r;
    }
};
}
