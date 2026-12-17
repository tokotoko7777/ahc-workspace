#pragma once
#include <algorithm>
#include <cassert>
#include <functional>
#include <numeric>
#include <utility>
#include <vector>

// Internal cut rewards have already been clipped to the fixed strip, and
// combine only the actual fixed adjacent days. Cost comparisons are strict.
namespace fixed_rail_envelope {
class CreditLimit {
    std::vector<long long> pref_;
public:
    explicit CreditLimit(const std::vector<int>& reward) {
        assert(reward.size() >= 2);
        std::vector<int> val(reward.begin()+1,reward.end()-1);
        for(int x:val)assert(x>=0);
        std::sort(val.begin(),val.end(),std::greater<>());
        pref_.assign(val.size()+1,0);
        for(std::size_t i=0;i<val.size();++i)pref_[i+1]=pref_[i]+val[i];
    }
    long long maximum(int distinct_cuts) const {
        assert(distinct_cuts>=0 && distinct_cuts<int(pref_.size()));
        return pref_[distinct_cuts];
    }
};

struct Range {
    long long lower,upper;
    bool excludes_strict_win(long long incumbent) const {return lower>=incumbent;}
    bool certifies_strict_win(long long incumbent) const {return upper<incumbent;}
};

// Coordinates between the two rails and outer walls are invariant. Neighbor
// wall length cancels. penalty is the exact achievable minimum area penalty.
inline Range cost(long long penalty,int degree,
                  int w0,int k0,const CreditLimit& c0,
                  int w1,int k1,const CreditLimit& c1) {
    assert(penalty>=0 && degree>=0 && degree<=2 && w0>0 && w1>0);
    const auto upper=penalty+1LL*degree*(1LL*w0*k0+1LL*w1*k1);
    return {upper-c0.maximum(k0)-c1.maximum(k1),upper};
}

// Cheap witness for the positive-height area lower bound, before wall reward
// selection. Repeated reductions past the first eligible unit all cost width.
inline std::vector<int> minimum_shortfall_lengths(const std::vector<int>& area,int width,int height) {
    assert(width>0 && !area.empty() && int(area.size())<=height);
    std::vector<int> len;
    std::vector<std::pair<int,int>> first;
    int sum=0;
    for(int a:area){
        assert(a>0);
        const int v=(a-1)/width+1,i=int(len.size());
        if(v>1)first.emplace_back(a-(v-1)*width,i);
        sum+=v;
        len.push_back(v);
    }
    if(sum<=height){len.back()+=height-sum;return len;}
    std::sort(first.begin(),first.end());
    int left=sum-height;
    for(auto [r,i]:first)if(left){
        --len[i];--left;
    }
    for(int& n:len)if(left){
        const int x=std::min(left,n-1);
        n-=x;left-=x;
    }
    assert(!left);
    return len;
}
}
