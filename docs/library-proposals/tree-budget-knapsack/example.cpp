#include "tree_budget_portfolio.hpp"
#include <cassert>
#include <iostream>

int main(){
    // 0 is a gate: after buying it for 2, both 1 and 2 can be taken.
    // 3 is an independent job with a high immediate return, 4 an existing
    // asset that may be upgraded twice. Node 5 is the virtual root.
    using Portfolio=portfolio::Forest<6,4>;
    Portfolio p;
    p.node[5]={-1,0,0,0,0}; // parent, acquisition cost, prize, # upgrades, each upgrade prize
    p.node[0]={5,2,1,0,0};
    p.node[1]={0,1,12,0,0};
    p.node[2]={0,1,14,0,0};
    p.node[3]={5,1,10,0,0};
    p.node[4]={5,0,0,2,6};
    const bool okay=p.go();
    assert(okay && p.best==27); // both branches share the gate
    Portfolio::Certificate c;
    const bool recovered=p.reconstruct(c,0);
    assert(recovered && c.value==27 && c.spent==4);
    assert(c.selected[0]&&c.selected[1]&&c.selected[2]);
    std::cout<<p.best<<' '<<p.forced_node[3]<<' '<<p.forced_upgrade[4]<<'\n';
}
