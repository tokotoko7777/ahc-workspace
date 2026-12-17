#pragma once
// https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/docs/ahc017-uniform-subtree-shift/uniform_subtree_shift.hpp
#include <limits>
#include <cassert>
namespace ahc {
// Rooted positive-weight graph, one removed edge that is a parent,
// and a valid exact old distance labeling. Feed the best remaining
// boundary arrival (or every such arrival) for each vertex of the cut
// subtree. Absent boundary entries are not fed. No edge addition here.
template<class Dist> struct uniform_subtree_shift {
    Dist best=std::numeric_limits<Dist>::max();
    Dist root_best=std::numeric_limits<Dist>::max();
    bool incoming=false,at_root=false;
    void offer(Dist old,Dist new_bound,bool root){
        assert(old<=new_bound);
        const Dist gap=new_bound-old;
        if(!incoming||gap<best)best=gap;
        incoming=true;
        if(root){
            if(!at_root||gap<root_best)root_best=gap;
            at_root=true;
        }
    }
    bool exact()const{return incoming&&at_root&&best==root_best;}
    Dist delta()const{assert(exact());return best;}
};
}
