#pragma once
// https://github.com/tokotoko7777/ahc-workspace
#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <cstdint>
#include <span>
#include <vector>
namespace ahc_reverse_harvest {
struct Day {
    unsigned eligible=0;
    int cap=0;
    std::array<int,9> payoff{};
};
struct Visible {unsigned reach;bool ok;};
struct Schedule { int value=-1;unsigned mask=0;std::vector<unsigned> now;int64_t transitions=0; };
template<class Scene,class Timeout>
Schedule solve(std::span<const Day> days,unsigned possible,int minPlaced,Scene query,Timeout late) {
    assert(possible<256 && days.size()<=100);
    if(std::popcount(possible)<minPlaced)return {};
    constexpr int M=256;
    const int active=1<<std::bit_width(possible);
    std::array<int,M> dp,next;
    // The parent of every reachable state is written on its transition.
    // No need to initialize the unused masks or additional future stages.
    std::array<std::array<uint8_t,M>,100> prev;
    std::fill_n(dp.begin(),active,-1);dp[0]=0;
    int64_t transitions=0;
    for(int h=int(days.size())-1;h>=0;--h){
        if(late())return {};
        const auto& d=days[h];std::fill_n(next.begin(),active,-1);
        for(unsigned b=possible;;b=(b-1)&possible){
            if(dp[b]>=0){
                const auto q=query(h,b);
                if(q.ok){
                    if(dp[b]>next[b]){next[b]=dp[b];prev[h][b]=0;}
                    const unsigned ready=(d.eligible&q.reach)&~b&possible;
                    for(unsigned x=ready;x;x=(x-1)&ready){
                        const int len=std::popcount(x);
                        if(len>d.cap)continue;
                        const int val=dp[b]+d.payoff[len];
                        ++transitions;
                        const unsigned target=b|x;
                        if(next[target]<val){
                            next[target]=val;prev[h][target]=uint8_t(x);
                        }
                    }
                }
            }
            if(!b)break;
        }
        std::copy_n(next.begin(),active,dp.begin());
    }
    Schedule s;s.transitions=transitions;
    for(unsigned mask=possible;;mask=(mask-1)&possible){
        if(dp[mask]>s.value&&std::popcount(mask)>=minPlaced&&query(-1,mask).ok)
            s.value=dp[mask],s.mask=mask;
        if(!mask)break;
    }
    if(s.value<0)return s;
    unsigned remain=s.mask;s.now.resize(days.size());
    for(unsigned i=0;i<days.size();++i){s.now[i]=prev[i][remain];remain^=s.now[i];}
    assert(!remain);
    return s;
}
}
