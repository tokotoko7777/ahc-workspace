#pragma once
// Signed constant shift. A boundary arc gives both an upper bound from the
// unchanged outside and a lower bound in the reverse direction.
#include <limits>
#include <algorithm>
#include <cassert>
namespace ahc {
template<class Dist> struct interval_subtree_shift {
    Dist lo=std::numeric_limits<Dist>::lowest(),hi=std::numeric_limits<Dist>::max();
    Dist root=std::numeric_limits<Dist>::max();
    bool incoming=false,at_root=false;
    void offer(Dist inside,Dist outside,Dist weight,bool through_root){
        const Dist diff=outside-inside,top=diff+weight;
        lo=std::max(lo,Dist(diff-weight));
        hi=std::min(hi,top);incoming=true;
        if(through_root){root=std::min(root,top);at_root=true;}
    }
    bool exact()const{return incoming&&at_root&&root==hi&&lo<=hi;}
    Dist delta()const{assert(exact());return hi;}
};
}
