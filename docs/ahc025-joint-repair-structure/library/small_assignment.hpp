#pragma once
// https://github.com/tokotoko7777/ahc-workspace
#include <array>
#include <limits>
#include <bit>
#include <cmath>
#include <algorithm>
#include <cassert>
// Exact assignment of up to seven rows. INF entries are forbidden.
// For ties keep the first optimal mask transition. Cost minimization.
namespace ahc_small_assignment {
constexpr int K=7;
struct Plan {
    double value=std::numeric_limits<double>::infinity();
    std::array<int,K> match{};
};
template<class Cost> Plan solve(int n,Cost cost){
    assert(n>=1&&n<=K);
    const int end=(1<<n)-1;
    constexpr double inf=std::numeric_limits<double>::infinity();
    std::array<double,1<<K> f;
    std::array<int,1<<K> p;
    std::fill_n(f.begin(),end+1,inf); f[0]=0.;
    for(int b=0;b<end;++b){
        if(!std::isfinite(f[b]))continue;
        const int i=std::popcount(unsigned(b));
        for(unsigned k=end^b;k;k&=k-1){
            const unsigned bit=k&-k;
            const int j=std::countr_zero(bit),x=b|bit;
            const double val=f[b]+cost(i,j);
            if(val<f[x]){f[x]=val;p[x]=j;}
        }
    }
    Plan ans;ans.value=f[end];if(!std::isfinite(ans.value))return ans;
    int b=end;
    for(int i=n-1;i>=0;--i){ans.match[i]=p[b];b^=1<<p[b];}
    return ans;
}
}
