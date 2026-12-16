#include "../library/grouped_conflict.hpp"
#include <cassert>
int main(){
    using namespace ahc_grouped_conflict;
    // The most valuable individual packages share one exclusive crop ID.
    const auto p=solve({{8,4},{6,0},{7,1},{3,0}},{3,12},[]{return false;});
    assert(p.complete&&p.weight==13&&p.used==6);
}
