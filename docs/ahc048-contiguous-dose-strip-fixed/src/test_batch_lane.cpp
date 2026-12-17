#pragma GCC optimize("O3")
#include <cassert>
#include <cstdint>
#include <iostream>
#include <random>
#include "batch_lane.hpp"
int main() {
    static_assert(ahc::batch_usage(7,12).fills==2);
    static_assert(ahc::batch_usage(7,12).depleted==1);
    static_assert(ahc::batch_usage(7,12).ready==2);
    static_assert(!ahc::batch_draw(7,12,3).allowed);
    static_assert(ahc::batch_draw(7,12,2).depleted);
    static_assert(ahc::batch_draw(7,14,2).new_batch);
    std::mt19937_64 rng(27906328598429ULL);
    int tested=0,chosen=0;
    for(unsigned c=1;c<=100;++c)for(int i=0;i<100;++i){
        std::uint64_t used=0,fills=0,empty=0,left=0;
        for(int j=0;j<120;++j){
            const auto u=ahc::batch_usage(c,used);
            assert(u.fills==fills&&u.depleted==empty&&u.ready==(left?left:c));
            auto k=rng()%(c+2);
            const auto d=ahc::batch_draw(c,used,k);
            assert(d.allowed==(k>0&&k<=(left?left:c)));
            if(d.allowed){
                assert(d.new_batch==!left);
                if(!left){left=c;++fills;}
                left-=k;used+=k;
                assert(d.depleted==!left);
                if(!left)++empty;
                ++chosen;
            }
            ++tested;
        }
    }
    std::cout<<tested<<" proposed draws, "<<chosen<<" legal\n";
}
