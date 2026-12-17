#include <iomanip>
#include <iostream>
#include "cycle_mass22.hpp"
int main(){
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);
  std::cout<<std::setprecision(26);
  for(int n;std::cin>>n;){
    std::vector<long double> w(n*n);
    for(auto& x:w){std::cin>>x;x=std::ldexp(x,-8);}
    auto u=cycle_mass22::upper(w,n);
    std::cout<<u.valid<<' '<<u.any_error<<' '<<u.score_factor_loss<<'\n';
  }
}
