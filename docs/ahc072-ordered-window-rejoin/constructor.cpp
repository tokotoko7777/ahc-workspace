#define AHC072_UNIT_TEST
#include "candidate.cpp"
int main(int argc,char**argv){
  ios::sync_with_stdio(false);cin.tie(nullptr);
  assert(argc==2);
  Problem p;p.read();Stats s;
  const auto e=Clock::now()+chrono::milliseconds(280);
  vector<Move> best;
  for(int i=0;i<8&&Clock::now()<e;++i){
     auto a=p.forest_construct(e,s,atoi(argv[1]),2279+i);
     if(!a.empty()&&(best.empty()||a.size()<best.size()))best=move(a);
  }
  const bool fallback=best.empty();
  if(fallback)best=p.greedy_itinerary(Clock::time_point::max());
  Sheet none;none.fill(-1);
  assert(p.boundary_ok(p.g0,none,best));
  cerr<<"moves="<<best.size()<<" forest_prefix="<<s.forest_prefix<<" forest_left="<<s.forest_left
      <<" forest_solved="<<s.forest_solved<<" forest_fallback="<<fallback<<'\n';
  for(auto m:best)cout<<m.p/p.n<<' '<<m.p%p.n<<' '<<int(m.k)<<' '<<dirs[m.d]<<' '<<int(m.z)<<'\n';
}
