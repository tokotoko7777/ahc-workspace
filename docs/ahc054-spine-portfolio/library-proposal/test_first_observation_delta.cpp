#pragma GCC optimize("O3")
#include "first_observation_delta.hpp"
#include <array>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <random>
#include <vector>
struct Read{int step,cell,value;bool operator==(const Read&)const=default;};
// The second address read at a step depends on the first cell read; the
// following step's addresses and early halt depend on the accumulated history.
std::vector<Read> play(const std::array<uint8_t,32>& a,bool initial) {
    std::vector<Read> result;
    uint32_t state=514223u;
    if(initial){state+=a[0];result.push_back({-1,0,a[0]});}
    for(int step=0;step<63;++step) {
        int u=(state>>3)&31;
        const int x=a[u];
        result.push_back({step,u,x});
        u=((x*163u)^(state>>5))&31;
        const int y=a[u];
        result.push_back({step,u,y});
        state^=(state<<7);state^=(state>>6);
        state=7233u*state+1009u+17u*x+799u*y;
        if((state&127u)==29u)break;
    }
    return result;
}
int main() {
    std::mt19937 rng(5451321);
    int identical=0,already_seen=0,changed_in_replay=0;
    for(int i=0;i<25000;++i){
        std::array<uint8_t,32> a{},b{};
        for(auto& t:a)t=rng()%9;
        b=a;
        for(int j=0;j<i%7;++j)b[rng()%a.size()]=rng()%9;
        auto x=play(a,i%2),y=play(b,i%2);
        const int end=x.back().step+1;
        std::array<int,32> when;when.fill(INT_MAX);
        for(auto t:x)when[t.cell]=std::min(when[t.cell],t.step);
        auto bound=ahc::first_observation_delta(end,when.size(),[&](int j){return when[j];},[&](int j){return a[j]!=b[j];});
        auto it=std::mismatch(x.begin(),x.end(),y.begin(),y.end());
        if(it.first==x.end()){assert(it.second==y.end()&&bound==end);++identical;}
        else if(it.first->step<0){assert(!bound);++already_seen;}
        else {assert(it.second!=y.end()&&bound==it.first->step&&it.first->cell==it.second->cell);++changed_in_replay;}
    }
    std::cout<<"25,000 branching replays: identical="<<identical<<", already public="<<already_seen<<", changed="<<changed_in_replay<<"\n";
}
