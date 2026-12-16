#pragma once
// https://github.com/tokotoko7777/ahc-workspace
#include <array>
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <span>
#include <vector>
namespace ahc_harvest_cut {
struct Mask {
    uint64_t lo=0,hi=0;
    void set(int d){if(d<64)lo|=uint64_t(1)<<d;else hi|=uint64_t(1)<<(d-64);}
    bool has(int d)const{return d<64?lo>>d&1:hi>>(d-64)&1;}
    Mask& operator|=(Mask x){lo|=x.lo;hi|=x.hi;return *this;}
    bool fail(Mask scope,Mask relief)const{return (lo&scope.lo&~relief.lo)||(hi&scope.hi&~relief.hi);}
};
inline Mask interval(int lo,int hi){
    if(hi<lo)return {};
    Mask q;
    if(lo<64)q.lo=(hi>=63?~uint64_t(0):((uint64_t(1)<<(hi+1))-1))&~((uint64_t(1)<<lo)-1);
    if(hi>=64)q.hi=((uint64_t(1)<<(hi-63))-1)&~((uint64_t(1)<<(lo<64?0:lo-64))-1);
    return q;
}
struct Job {int vertex,latest,harvest;};
class Bound {
    std::array<Mask,400> unsafe{},not_reached{};
public:
    Bound(const std::vector<std::vector<int>>& g,int root,int T,std::span<const Job> jobs){
        assert(g.size()<=400&&T<=100);
        // It is deliberately an optimistic graph. The duration [S,D) is
        // mandatory occupation under *every* choice of actual planting day.
        std::array<std::array<unsigned char,400>,101> shut{},due{};
        for(auto [v,s,d]:jobs){
            for(int t=s;t<d;++t)shut[t][v]=1;
            due[d][v]=1;
        }
        const int n=g.size();
        for(int t=1;t<=T;++t){
            std::array<int,400> num,low;num.fill(-1);
            int seq=0;
            auto visit=[&](auto&& self,int v,int par)->int{
                num[v]=low[v]=seq++;
                int total=due[t][v];
                if(total)unsafe[v].set(t);
                for(int u:g[v])if(u!=par&&!shut[t][u]){
                    if(num[u]>=0)low[v]=std::min(low[v],num[u]);
                    else{
                        const int w=self(self,u,v);total+=w;
                        if(low[u]>=num[v]&&w)unsafe[v].set(t);
                        low[v]=std::min(low[v],low[u]);
                    }
                }
                return total;
            };
            if(!shut[t][root])visit(visit,root,-1);
            for(int v=0;v<n;++v)if(num[v]<0)not_reached[v].set(t);
        }
    }
    // All removed jobs are credited optimistically by adding every phase
    // where they were a blocker or a harvest obligation. This can miss
    // rejections, but it can never exclude a previously legitimate repair.
    bool keeps(Job x,Mask removedRelief)const{
        return !unsafe[x.vertex].fail(interval(x.latest,x.harvest-1),removedRelief)
           && (!not_reached[x.vertex].has(x.harvest)||removedRelief.has(x.harvest));
    }
};
}
