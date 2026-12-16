#pragma once
// Source repository: https://github.com/tokotoko7777/ahc-workspace
#include <array>
namespace ahc::balance {
// H,L,U are disjoint; S,T are subsets of U. H and L are fixed anchor sets.
// For score W(H or S)^2+W(L or (U minus S))^2 as a function of S, the difference
// between S and T is twice the product of the signed differences in the rows.
// cut means set difference.
template<class Set>
std::array<std::array<Set,2>,2> two_bin_squared_contrasts(
    const Set& H,const Set& L,const Set& U,const Set& S,const Set& T
) {
    return {{{S.cut(T),T.cut(S)}, {H|S.cut(S.cut(T)),L|U.cut(S|T)}}};
}
}
