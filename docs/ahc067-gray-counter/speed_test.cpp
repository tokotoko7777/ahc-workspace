#pragma GCC optimize("O3")
#define main original_solver_entry
#include "candidate.cpp"
#undef main
int main(){
  Maker p;assert(p.read());
  Maker::Flat a(p);
  vector<vector<bool>> before,after;const int runs=4;
  auto t=Clock::now();
  for(int i=0;i<runs;++i){
    vector<bool> gone(p.edges.size());RNG r{6712193u+332419u*i};
    p.thin(gone,30,r,Clock::time_point::max());before.push_back(gone);
  }
  auto v=chrono::duration<double,milli>(Clock::now()-t).count();
  t=Clock::now();
  for(int i=0;i<runs;++i){
    vector<bool> gone(p.edges.size());RNG r{6712193u+332419u*i};
    a.thin(gone,30,r,Clock::time_point::max());after.push_back(gone);
  }
  auto u=chrono::duration<double,milli>(Clock::now()-t).count();
  assert(before==after);
  cout<<runs<<','<<v<<','<<u<<'\n';
}
