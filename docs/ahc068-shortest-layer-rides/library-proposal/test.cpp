#pragma GCC optimize("O3")
#include "window-involution.hpp"
#include <algorithm>
#include <cassert>
#include <iostream>
#include <numeric>
#include <random>
int main(){
 std::mt19937 rng(68121995);
 for(int i=0;i<12000;++i){
  std::array<int,48> a,b,m,x,std0;
  std::iota(a.begin(),a.end(),0);b=m=x=std0=a;
  std::shuffle(x.begin(),x.end(),rng);
  for(int k=0;k<48;k+=2)if(rng()%2)std::swap(a[x[k]],a[x[k+1]]);
  std::shuffle(x.begin(),x.end(),rng);
  for(int k=0;k<48;k+=2)if(rng()%2)std::swap(b[x[k]],b[x[k+1]]);
  std::shuffle(m.begin(),m.end(),rng);
  auto l=ahc::window_involution_left(a,m,b),r=ahc::window_involution_right(a,m,b);
  for(int k=0;k<48;++k)assert(m[l[k]]==b[m[a[k]]]&&r[m[k]]==b[m[a[k]]]);
 }
 std::cout<<"12000 arbitrary window-permutation compositions matched\n";
}
