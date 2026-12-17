#pragma GCC optimize("O3")
#include "../library/certified_query_splice.hpp"
#include <cassert>
int main(){
    using namespace ahc_query_splice;
    std::vector<Edge> T={{0,1},{1,3},{3,2},{3,4}};
    const int q[]={0,1,2,4};
    // Query vertices need not induce a connected tree in T.
    const Edge reply[]={{0,2},{2,4},{1,4}};
    auto tx=plan(5,T,q,reply,[](int,int){return 1.f;});
    assert(tx.size()==1&&tx[0].slot==0);
    for(auto x:tx)T[x.slot]=reply[x.oracle_slot];
}
