#include "../library/harvest_frontier.hpp"
#include <cassert>
int main(){
    using namespace ahc_harvest_frontier;
    std::vector<Day> day(2);
    day[0].eligible=3;day[1].eligible=6;
    for(auto& d:day){d.cap=1;d.payoff[1]=5;}
    const auto g=solve(day,7,2,3,0,
        [](int,unsigned closed){return Visible{7u&~closed,true};},
        []{return false;});
    // Three region masks have the same primary score and leave
    // different cells open for the next packing pass.
    assert(g.options.size()==3&&g.nearMasks==3);
    for(const auto& p:g.options)assert(p.value==10);
}
