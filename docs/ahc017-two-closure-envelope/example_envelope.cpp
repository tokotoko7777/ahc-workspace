#include "tight_envelope.hpp"
#include <array>
#include <cassert>
#include <tuple>
#include <utility>
#include <vector>

// 0--1--3 and 0--2--3 both cost 2; 0--3 costs 3.
// Closing one branch leaves dist(3)=2. Closing both gives dist(3)=3,
// so max(singleton distances) is NOT a valid exact answer.
int main(){
    using I=std::array<int,4>;
    struct Patch{
        I d,p;
        int distance(int v)const{return d[v];}
        int parent(int v)const{return p[v];}
        std::span<const int> changed()const{return {};}
    };
    const I d{0,1,1,2},t{-1,0,1,2};
    Patch close_a{d,{-1,0,1,3}},close_b{d,t};
    const std::array<std::tuple<int,int,int>,5> ends{{
        {0,1,1},{0,2,1},{1,3,1},{2,3,1},{0,3,3}
    }};
    ahc::tight_envelope<4> env;
    const int marked[1]{3};
    auto original=[&](int v){return d[v];};
    auto old_parent=[&](int v){return t[v];};
    auto children=[&](int v,auto use){if(v==0){use(1);use(2);}else if(v==1)use(3);};
    auto parent=[&](int v,int e){auto [i,j,w]=ends[e];return std::pair{i^j^v,w};};
    auto adjacent=[&](int v,auto cb){
        for(int e=0;e<int(ends.size());++e){auto [a,b,w]=ends[e];if(a==v||b==v)cb(a^b^v,w,e);}
    };
    auto keep_b=[&](int e){return e!=2&&e!=4;};
    auto neither=[&](int e){return e!=2&&e!=3;};
    auto pass=env.prove(0,4,original,old_parent,close_a,close_b,marked,children,parent,adjacent,keep_b);
    assert(pass.exact&&pass.lower_sum==4);
    auto fail=env.prove(0,4,original,old_parent,close_a,close_b,marked,children,parent,adjacent,neither);
    assert(!fail.exact&&fail.lower_sum==4);
}
