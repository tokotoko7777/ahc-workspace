#pragma once
// https://github.com/tokotoko7777/ahc-workspace
#include <array>
#include <bitset>
#include <cassert>
#include <cstddef>
#include <vector>

// A tape with planting and harvest stages can be projected to the entrance-
// reachable empty set right before planting each time t. Each crop on the
// legal tape keeps both endpoints (plant p, harvest D plus 1) in its field
// calendar and no intermediate dates. An explicit outside vertex makes
// planting the boundary's entrance cell itself legal.
namespace calendar_tape_projection {
struct Crop {int s,d;};
struct Event {int id,v,p;};
template<int N,int Q>
struct Projection {
    static_assert(Q>=4&&Q<=126);
    using Mask=unsigned __int128;
    enum class Error {none,dimensions,graph,invalid_task,duplicate_crop,overlap,plant_blocked,harvest_blocked};
    static Mask bit(int d){return Mask(1)<<d;}
    Error error=Error::none;
    int invalid=-1;
    int n=0,exit=-1,period=0;
    long long visits=0;
    std::array<std::vector<int>,N> adj;
    std::array<std::bitset<N>,Q> open{};
    std::array<Mask,N> day{};
    std::array<Mask,N> occupied{};

    template<class Graph,class Crops,class Tape>
    bool construct(const Graph& edges,int cells,int entrance,int t,const Crops& crops,const Tape& tape) {
        n=cells+1;exit=cells;period=t;invalid=-1;error=Error::none;visits=0;
        auto reject=[&](Error why,int i){error=why;invalid=i;return false;};
        if(cells<=0||cells>=N||entrance<0||entrance>=cells||t<2||t+1>=Q)
            return reject(Error::dimensions,-1);
        occupied.fill(0);day.fill(0);
        for(auto& p:open)p.reset();
        for(int i=0;i<cells;++i){
            adj[i].assign(edges[i].begin(),edges[i].end());
            for(int j:adj[i])if(j<0||j>=cells)return reject(Error::graph,i);
        }
        adj[exit].assign(1,entrance);adj[entrance].push_back(exit);
        std::vector<unsigned char> used(crops.size());
        for(int i=0;i<int(tape.size());++i){
            const auto e=tape[i];
            if(e.id<0||e.id>=int(crops.size())||e.v<0||e.v>=cells)
                return reject(Error::invalid_task,i);
            const auto c=crops[e.id];
            if(e.p<1||e.p>c.s||c.s>=c.d||c.d>t)
                return reject(Error::invalid_task,i);
            if(used[e.id]++)return reject(Error::duplicate_crop,i);
            // Crop does not yet block its planting stage, is still present
            // at the beginning of its harvest month's planting stage.
            const Mask x=bit(c.d+1)-bit(e.p+1);
            if(occupied[e.v]&x)return reject(Error::overlap,i);
            occupied[e.v]|=x;
        }
        for(int time=1;time<=t+1;++time){
            const Mask b=bit(time);
            auto& map=open[time];
            int queue[N],tail=1;queue[0]=exit;map[exit]=true;day[exit]|=b;
            for(int at=0;at<tail;++at){
                const int u=queue[at];++visits;
                for(int v:adj[u])if(!map[v]&&!(occupied[v]&b)){
                    map[v]=true;day[v]|=b;queue[tail++]=v;
                }
            }
            // AHC023 declares a connected irrigation graph; callers using a
            // different graph may not expose disconnected dummy fields.
            if((time==1||time==t+1)&&tail!=n)return reject(Error::graph,-1);
        }
        for(int i=0;i<int(tape.size());++i){
            const auto e=tape[i];
            if(!open[e.p][e.v])return reject(Error::plant_blocked,i);
            if(!open[crops[e.id].d+1][e.v])return reject(Error::harvest_blocked,i);
        }
        return true;
    }
};
} // namespace calendar_tape_projection
