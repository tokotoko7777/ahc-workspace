#pragma once
#include "packet.hpp"
namespace full_load {
struct Reach {
    bool enabled=false;
    std::vector<int> distance;
    bool possibly(int p) const {
        if(!enabled)return true;
        assert(0<=p&&p<int(distance.size()));
        return distance[p]>=0;
    }
};
inline Reach precheck(const relay72::Board& b,const relay72::State& after_selected,int home,int amount){
    if(amount!=relay72::height_limit)return {};
    assert(int(after_selected.size())==b.cells&&0<=home&&home<b.cells&&b.open[home]);
    Reach r{true,std::vector<int>(b.cells,-1)};
    // The ordinary input always has an empty nest. Keeping this case
    // specified makes the precheck safe on a generic frozen boundary too.
    if(after_selected[home].h)return r;
    std::vector<int> q{home};r.distance[home]=0;
    for(std::size_t i=0;i<q.size();++i){
        const int p=q[i];
        for(auto& ray:b.at[p]){
            const int w=ray[1];
            if(w>=0&&!after_selected[w].h&&r.distance[w]<0){
                r.distance[w]=r.distance[p]+1;
                q.push_back(w);
            }
        }
    }
    return r;
}
}
