#pragma GCC optimize("O3")
#include "../library/ordinal_multiset_dominance.hpp"
#include <cassert>
int main(){
    // From actual observations, x <= a, x <= b and y <= a.
    // Need to insert x,y and remove a,b. Greedy x->a would block y,
    // but the certificate reallocates x->b, y->a.
    const int x=0,y=1,a=2,b=3;
    const int add[]={x,y},rm[]={a,b};
    auto leq=[&](int i,int j){return i==j||(i==x&&(j==a||j==b))||(i==y&&j==a);};
    auto m=ahc_ordinal::dominate<int>(add,rm,leq);
    assert(m.certified()&&m.matched_removed[0]==1&&m.matched_removed[1]==0);
}
