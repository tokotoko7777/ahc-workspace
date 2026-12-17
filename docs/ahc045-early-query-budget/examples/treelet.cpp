#pragma GCC optimize("O3")
#include "../library/replace_induced_tree.hpp"
#include <cassert>
int main(){
    using namespace ahc_forest;
    std::vector<edge> tree={{0,1},{1,2},{2,3},{2,4}};
    const int connected[]={0,1,2}, disconnected[]={0,3,4};
    const edge fresh[]={{0,1},{0,2}}, bad[]={{0,3},{3,4}};
    assert(replace_induced_tree(5,tree,connected,fresh));
    auto before=tree;
    assert(!replace_induced_tree(5,tree,disconnected,bad) && tree==before);
}
