#pragma GCC optimize("O3")
#define main ahc054_submission_main
#include "final_solver.cpp"
#undef main
int main(int argc,char** argv){
  assert(argc>1);
  cout<<"case,spine,old_ms,flat_ms\n";
  vector<int> path;
  for(int i=1;i<argc;++i){
    ifstream f(argv[i]);assert(f);
    auto* prev=cin.rdbuf(f.rdbuf());
    Problem a;a.read();cin.rdbuf(prev);
    auto b=a;
    using mil=chrono::duration<double,milli>;
    const auto t0=Clock::now();
    path=a.trail(t0+chrono::seconds(20));
    const auto t1=Clock::now();
    auto flat=flat_trail(b,t1+chrono::seconds(20));
    const auto t2=Clock::now();
    assert(flat==path&&a.rng()==b.rng());
    cout<<i<<','<<path.size()-1<<','<<mil(t1-t0).count()<<','<<mil(t2-t1).count()<<'\n';
  }
}
