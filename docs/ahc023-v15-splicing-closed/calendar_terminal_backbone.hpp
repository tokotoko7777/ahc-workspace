#pragma once
// https://github.com/tokotoko7777/ahc-workspace
#include "calendar_tape_projection.hpp"
#include <algorithm>
#include <cstdint>
#include <functional>
#include <limits>
#include <queue>
#include <utility>

namespace calendar_tape_projection {
template<int N,int Q>
struct Backbone {
    using Project=Projection<N,Q>;
    using Mask=typename Project::Mask;
    static Mask bit(int t){return Project::bit(t);}
    std::array<Mask,N> day{};
    std::array<std::bitset<N>,Q> terminal{};
    long long visits=0,openCount=0;
    static int lo(Mask x) {
        assert(x);const uint64_t s=x;
        return s?__builtin_ctzll(s):64+__builtin_ctzll(uint64_t(x>>64));
    }
    static int hi(Mask x) {
        assert(x);const uint64_t s=x>>64;
        return s?127-__builtin_clzll(s):63-__builtin_clzll(uint64_t(x));
    }
    template<class Crops,class Tape>
    void reduce(const Project& p,const Crops& crops,const Tape& tape,int mode) {
        assert(p.error==Project::Error::none);
        assert(mode==1||mode==2);
        day.fill(0);visits=0;openCount=0;
        for(auto& x:terminal)x.reset();
        for(auto e:tape){
            terminal[e.p][e.v]=true;
            terminal[crops[e.id].d+1][e.v]=true;
        }
        const int last=p.period+1;
        const Mask ends=bit(1)|bit(last);
        for(int u=0;u<p.n;++u)day[u]=ends;
        day[p.exit]=bit(last+1)-bit(1);
        openCount=2*p.n;
        for(int q=2;q<last;++q){
            ++openCount;
            const auto& full=p.open[q];
            auto remains=terminal[q];
            if(remains.none())continue;
            int parent[N];std::fill_n(parent,p.n,-1);
            parent[p.exit]=p.exit;
            if(mode==1){
                int list[N],len=1;list[0]=p.exit;
                for(int k=0;k<len&&remains.any();++k){
                    const int u=list[k];++visits;
                    for(int v:p.adj[u])if(full[v]&&parent[v]<0){
                        parent[v]=u;list[len++]=v;remains.reset(v);
                    }
                }
            }else {
                // Long chunks of legitimately unoccupied time are good
                // crop-placement inventory. Avoid splitting them with
                // discretionary walking cells when a short alternative exists.
                const auto b=bit(q);
                auto cost=[&](int u){
                    if(terminal[q][u])return 0;
                    const Mask x=p.occupied[u],a=x&(b-1),c=x&~(b|(b-1));
                    const int before=a?hi(a):0,after=c?lo(c):last+1;
                    return 1+std::min(20,(after-before-1)/4);
                };
                using E=std::pair<int,int>;
                std::priority_queue<E,std::vector<E>,std::greater<E>> queue;
                int dst[N];std::fill_n(dst,p.n,std::numeric_limits<int>::max()/2);
                dst[p.exit]=0;queue.emplace(0,p.exit);
                while(!queue.empty()&&remains.any()){
                    const auto [base,u]=queue.top();queue.pop();
                    if(base!=dst[u])continue;
                    ++visits;remains.reset(u);
                    if(remains.none())break;
                    for(int v:p.adj[u])if(full[v]){
                        const int nd=base+cost(v);
                        if(nd<dst[v])dst[v]=nd,parent[v]=u,queue.emplace(nd,v);
                    }
                }
            }
            assert(remains.none());
            std::bitset<N> used;used[p.exit]=true;
            for(auto todo=terminal[q];todo.any();){
                const int start=todo._Find_first();todo.reset(start);
                for(int u=start;!used[u];u=parent[u]){
                    assert(0<=u&&u<p.n&&parent[u]>=0&&full[u]);
                    used[u]=true;day[u]|=bit(q);++openCount;
                }
            }
        }
    }
};
} // namespace calendar_tape_projection
