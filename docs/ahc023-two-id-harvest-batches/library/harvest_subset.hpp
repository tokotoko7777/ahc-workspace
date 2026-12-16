#pragma once
// https://github.com/tokotoko7777/ahc-workspace
#include <array>
#include <bit>
#include <cassert>
#include <cstdint>
#include <algorithm>
#include <vector>
namespace ahc_harvest {
constexpr int LANES=8,MAXMASK=1<<LANES,MAXTIMES=30;
struct Stage {
    unsigned eligible=0;
    // Initial entries of prefix list are the yields of 0..capacity distinct
    // jobs at this date, in order of the highest yield first.
    int cap=0;
    std::array<int,LANES+1> value{};
    std::array<unsigned,LANES> require{};
};
struct Result {
    int value=-1,states=0,transitions=0;
    std::array<unsigned,MAXTIMES> today{};
};
template<class Stop>
Result schedule(const std::vector<Stage>& days,int n,unsigned final,Stop&& stop) {
    assert(n>=0&&n<=LANES&&final<(1u<<n)&&days.size()<=MAXTIMES);
    Result result;
    if(!final){result.value=0;return result;}
    const int M=1<<n;
    int old[MAXMASK],cur[MAXMASK];uint8_t last[MAXTIMES][MAXMASK]{};
    std::fill_n(old,M,-1);old[0]=0;
    int live[MAXMASK]={0},count=1;
    for(int d=0;d<int(days.size());++d){
        if(stop())return result;
        const auto& a=days[d];
        const unsigned permit=a.eligible&final;
        if(!permit||a.cap<=0)continue;
        std::copy_n(old,M,cur);
        unsigned depends[MAXMASK]{};
        for(unsigned k=permit;k;k=(k-1)&permit){
            const unsigned bit=k&(-k);
            depends[k]=a.require[std::countr_zero(bit)]&final;
        }
        // Union each subset's prerequisites from its lower-value predecessors.
        for(unsigned k=0;k<=permit;++k)if((k&~permit)==0&&k){
            const unsigned bit=k&(-k);
            depends[k]|=depends[k^bit];
        }
        const int lastCount=count;
        for(int j=0;j<lastCount;++j){
            const unsigned b=live[j];
            const unsigned left=permit&~b;
            if(!left)continue;
            ++result.states;
            for(unsigned k=left;k;k=(k-1)&left){
                const unsigned z=b|k;
                const int t=std::popcount(k);
                if(t>a.cap||(depends[k]&~z))continue;
                ++result.transitions;
                const int value=old[b]+a.value[t];
                if(value>cur[z]){
                    if(cur[z]<0)live[count++]=z;
                    cur[z]=value;last[d][z]=uint8_t(k);
                }
            }
        }
        std::copy_n(cur,M,old);
    }
    result.value=old[final];
    if(result.value<0)return result;
    unsigned todo=final;
    for(int d=int(days.size())-1;d>=0;--d){
        const unsigned z=last[d][todo];
        result.today[d]=z;todo^=z;
    }
    assert(todo==0);
    return result;
}
inline Result greedy(const std::vector<Stage>& days,int n,unsigned final) {
    Result out;unsigned done=0;
    int value=0;
    for(int d=0;d<int(days.size())&&done!=final;++d){
        const auto& a=days[d];const unsigned ready=a.eligible&final&~done;
        int best=-1;unsigned chosen=0;
        for(unsigned k=ready;k;k=(k-1)&ready){
            const unsigned z=done|k;const int count=std::popcount(k);
            if(count>a.cap)continue;
            bool legal=true;
            for(unsigned todo=k;todo;todo&=todo-1)
                if(a.require[std::countr_zero(todo)]&final&~z){legal=false;break;}
            if(legal&&a.value[count]>best)best=a.value[count],chosen=k;
        }
        if(chosen){
            done|=chosen;value+=best;out.today[d]=chosen;
        }
    }
    out.value=done==final?value:-1;
    return out;
}
}
