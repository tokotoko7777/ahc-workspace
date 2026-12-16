#pragma once
// https://github.com/tokotoko7777/ahc-workspace
#include "reverse_harvest_masks.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <cstdint>
#include <limits>
#include <span>
#include <vector>
// A finite DP optimum for each exact planted mask; downstream utility need
// not agree with the ordering by primary score.
namespace ahc_harvest_frontier {
using Day=ahc_reverse_harvest::Day;
using Visible=ahc_reverse_harvest::Visible;
struct Option {
    int value=-1, exposure=0;
    unsigned mask=0;
    std::vector<unsigned> now;
};
struct Answer {
    std::vector<Option> options;
    int64_t transitions=0;
    int feasibleMasks=0,nearMasks=0,shapeTrials=0;
};
template <class Scene,class Timeout>
Answer solve(std::span<const Day> d,unsigned possible,int minPlaced,int caps,int slack,
             Scene q,Timeout late) {
    assert(possible<256 && d.size()<=100 && caps>=1 && caps<=4 && slack>=0);
    constexpr int M=256;
    const int active=1<<std::bit_width(possible);
    struct Rank {int value=-1,exp=0;};
    std::array<Rank,M> dp,nxt;
    std::array<std::array<uint8_t,M>,100> prev;
    std::fill_n(dp.begin(),active,Rank{});dp[0].value=0;
    Answer a;
    for(int h=int(d.size())-1;h>=0;--h){
        if(late())return {};
        std::fill_n(nxt.begin(),active,Rank{});
        for(unsigned b=possible;;b=(b-1)&possible){
            if(dp[b].value>=0){
                const auto vis=q(h,b);
                if(vis.ok){
                    // Reach exposure in the half-open phase where current
                    // jobs are already harvested, retaining future jobs.
                    const int exp=dp[b].exp+std::popcount(vis.reach&possible&~b);
                    if(dp[b].value>nxt[b].value){
                        nxt[b]={dp[b].value,exp};prev[h][b]=0;
                    }
                    const unsigned allowed=d[h].eligible&vis.reach&~b&possible;
                    for(unsigned x=allowed;x;x=(x-1)&allowed){
                        int w=std::popcount(x);
                        if(w>d[h].cap)continue;
                        ++a.transitions;
                        const unsigned y=b|x;
                        const int value=dp[b].value+d[h].payoff[w];
                        // Stable ties reproduce the original primary DP.
                        if(nxt[y].value<value){
                            nxt[y]={value,exp};prev[h][y]=uint8_t(x);
                        }
                    }
                }
            }
            if(!b)break;
        }
        std::copy_n(nxt.begin(),active,dp.begin());
    }
    int best=-1;unsigned which=0;
    std::array<unsigned,M> valid{};
    unsigned count=0;
    for(unsigned x=possible;;x=(x-1)&possible){
        if(dp[x].value>=0&&std::popcount(x)>=minPlaced&&q(-1,x).ok){
            valid[count++]=x;
            if(dp[x].value>best)best=dp[x].value,which=x;
        }
        if(!x)break;
    }
    a.feasibleMasks=count;
    if(!count)return a;
    auto append=[&](unsigned x){
        Option p;p.value=dp[x].value;p.exposure=dp[x].exp;p.mask=x;
        p.now.resize(d.size());
        unsigned remain=x;
        for(unsigned h=0;h<d.size();++h){
            p.now[h]=prev[h][remain];
            remain^=p.now[h];
        }
        assert(!remain);
        a.options.push_back(std::move(p));
    };
    append(which);
    std::array<unsigned,M> remaining;
    unsigned num=0;
    for(unsigned j=0;j<count;++j){
        const unsigned x=valid[j];
        if(dp[x].value+slack>=best){
            ++a.nearMasks;
            if(x!=which)remaining[num++]=x;
        }
    }
    while(int(a.options.size())<caps&&num>0){
        // Keep distinct retained regions. Favor mask diversity and a
        // longer reachable free calendar, rather than score-only ties.
        int top=-1;std::array<int,4> priority{};
        for(unsigned j=0;j<num;++j){
            const unsigned x=remaining[j];
            int distance=9;
            for(auto const& o:a.options)distance=std::min(distance,std::popcount(x^o.mask));
            const std::array<int,4> score{distance,dp[x].exp,dp[x].value,int(x)};
            if(top<0||score>priority)top=j,priority=score;
        }
        assert(top>=0);append(remaining[top]);remaining[top]=remaining[--num];++a.shapeTrials;
    }
    return a;
}
}
