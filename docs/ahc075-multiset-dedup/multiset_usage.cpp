#pragma GCC optimize("O3")
#include "multiset_walk.hpp"
#include <cassert>
#include <set>
#include <vector>
int main(){
    multiset_walk::Counter catalog;
    // Five weights, including one at each end of the range 1..4.
    multiset_walk::Walk cycle;
    cycle.reset(catalog.ways(5,4),17,11);
    std::set<std::vector<int>> distinct;
    while(!cycle.empty()){
        std::vector<int> weights(5);
        catalog.decode(5,4,cycle.next(),weights.data());
        assert(distinct.insert(weights).second);
    }
    assert(distinct.size()==20);
}
