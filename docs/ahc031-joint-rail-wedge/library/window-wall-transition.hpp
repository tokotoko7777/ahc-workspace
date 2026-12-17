#pragma once
// Exact union and symmetric difference of axis-aligned edge intervals.
#include <algorithm>
#include <cassert>
#include <compare>
#include <cstdint>
#include <limits>
#include <vector>
namespace wall_window {
struct Segment{
    int axis,line,lo,hi;
    auto operator<=>(const Segment&)const=default;
};
using Walls=std::vector<Segment>;
inline Walls canonical(Walls a){
    std::sort(a.begin(),a.end());
    Walls out;
    for(auto b:a){
        assert(b.lo<b.hi);
        if(!out.empty()&&out.back().axis==b.axis&&out.back().line==b.line&&b.lo<=out.back().hi)
            out.back().hi=std::max(b.hi,out.back().hi);
        else out.push_back(b);
    }
    return out;
}
inline int difference(const Walls& a,const Walls& b){
    int total=0;
    for(auto q:a)total+=q.hi-q.lo;
    for(auto q:b)total+=q.hi-q.lo;
    for(std::size_t i=0,j=0;i<a.size()&&j<b.size();){
        auto x=a[i],y=b[j];
        if(x.axis!=y.axis){if(x.axis<y.axis)++i;else ++j;continue;}
        if(x.line!=y.line){if(x.line<y.line)++i;else ++j;continue;}
        total-=2*std::max(0,std::min(x.hi,y.hi)-std::max(x.lo,y.lo));
        i+=x.hi<=y.hi;j+=y.hi<=x.hi;
    }
    assert(total>=0);
    return total;
}
struct State{Walls walls;int unary;bool permitted;};
struct Plan{long long cost=std::numeric_limits<long long>::max()/4;std::vector<int> route;uint64_t turns=0;};
inline Plan fit(const std::vector<std::vector<State>>& choices,const Walls* left,const Walls* right){
    Plan r;
    if(choices.empty())return r;
    const auto inf=r.cost;
    std::vector<long long> value;
    std::vector<std::vector<int>> parent;
    int d=0;
    for(const auto& day:choices){
        std::vector<long long> next(day.size(),inf);
        parent.emplace_back(day.size(),-1);
        for(int k=0;k<int(day.size());++k)if(day[k].permitted){
            const auto& a=day[k];long long z=0;
            if(d==0)z=left?difference(*left,a.walls):0;
            else{
                z=inf;
                for(int j=0;j<int(value.size());++j)if(value[j]<inf){
                    ++r.turns;
                    const auto a0=value[j]+difference(choices[d-1][j].walls,a.walls);
                    if(a0<z)z=a0,parent[d][k]=j;
                }
            }
            if(z<inf)next[k]=z+a.unary;
        }
        value.swap(next);++d;
    }
    int i=-1;
    for(int j=0;j<int(value.size());++j)if(value[j]<inf){
        const long long g=value[j]+(right?difference(choices.back()[j].walls,*right):0);
        if(g<r.cost)r.cost=g,i=j;
    }
    if(i<0)return r;
    r.route.resize(d);
    while(d-->0){r.route[d]=i;i=parent[d][i];}
    return r;
}
}
