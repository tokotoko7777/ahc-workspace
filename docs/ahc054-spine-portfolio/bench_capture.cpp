#define main wrap_main54
#include "final_solver.cpp"
#undef main
int main(int argc,char** argv){
  vector<Problem> cases;
  for(int i=1;i<argc;++i){
    ifstream in(argv[i]);assert(in);
    auto* save=cin.rdbuf(in.rdbuf());Problem p;p.read();cin.rdbuf(save);
    cases.push_back(move(p));
  }
  long long ns[2]{};
  int trials=0, paths=0,distinct=0;
  for(int i=0;i<int(cases.size());++i)for(int r=0;r<3;++r){
    Problem p[2]{cases[i],cases[i]};
    vector<vector<int>> alternatives;
    vector<int> x[2];
    for(int j=0;j<2;++j){
      const int arm=(r+i+j)%2;
      const auto t=Clock::now();
      x[arm]=flat_trail(p[arm],t+chrono::seconds(4),30,arm?&alternatives:nullptr);
      ns[arm]+=chrono::duration_cast<chrono::nanoseconds>(Clock::now()-t).count();
    }
    assert(x[0]==x[1]&&p[0].rng()==p[1].rng());++trials;
    paths+=alternatives.size();
    sort(alternatives.begin(),alternatives.end());
    distinct+=int(unique(alternatives.begin(),alternatives.end())-alternatives.begin());
  }
  cout<<"Same 30 starts, "<<trials<<" batches, "<<paths<<" finished paths, "
      <<distinct<<" distinct (per batch); longest path and RNG exact.\n"
      <<"No capture "<<ns[0]/1e6<<" ms; all routes captured "<<ns[1]/1e6<<" ms.\n";
}
