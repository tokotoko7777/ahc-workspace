#pragma GCC optimize("O3")
#define main internal_solver_entry
#include "candidate.cpp"
#undef main
#ifndef AHC068_PASS
#define AHC068_PASS 1
#endif
int main(){
  ios::sync_with_stdio(false);cin.tie(nullptr);
  Problem p;p.read();auto stop=Clock::time_point::max();
  auto best=p.solve(false,stop);
  auto q=p.solve(true,stop);if(q.size()<best.size())best=move(q);
  p.graph_metric();
  q=p.solve(true,stop,2);if(q.size()<best.size())best=move(q);
  int warm=best.size();Plans sr(p);Fusion f(sr);
  if constexpr(AHC068_PASS==1)f.compact(best,8,stop);
  if constexpr(AHC068_PASS==2)f.compact_both(best,24,stop);
  emit(best);
  cerr<<"turns="<<best.size()<<" warm="<<warm<<" fused="<<f.fused<<" canceled="<<f.canceled<<"\n";
}
