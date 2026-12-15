#pragma GCC optimize("O3")
#include "engine.hpp"
int main(){
  ios::sync_with_stdio(false);cin.tie(nullptr);
  World w;w.read(cin);uint32_t x=66021991;
  vector<vector<int>> orders(48,vector<int>(w.m));
  for(auto& a:orders){iota(a.begin(),a.end(),0);mt19937 g(rn(x));shuffle(a.begin(),a.end(),g);}
  vector<C> before,after;
  auto t=Clock::now();
  for(auto& a:orders){Nav nav(w,"FFFFFF");before.push_back(nav.eval(a));}
  const auto cold=chrono::duration<double,milli>(Clock::now()-t).count();
  t=Clock::now();
  Nav nav(w,"FFFFFF");
  for(auto& a:orders)after.push_back(nav.eval(a));
  const auto hot=chrono::duration<double,milli>(Clock::now()-t).count();
  assert(before==after);
  cout<<w.n<<','<<w.m<<','<<before.size()<<','<<cold<<','<<hot<<','<<before.front()<<'\n';
}
