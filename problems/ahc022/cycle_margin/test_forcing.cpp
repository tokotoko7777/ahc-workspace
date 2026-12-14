#define AHC022_NO_MAIN
#include "cycle-rebuild.cpp"

int main(){
  using namespace cycle_rebuild;
  long long checked=0, enumerated=0, truncated=0;
  auto verify=[&](const vector<vector<double>>& c){
    const int n=c.size();
    vector<int> p(n);
    const auto m=solve(c);
    const auto old=hungarian_minimum_assignment(c);
    for(int i=0;i<n;++i)assert(old[i]==m.exit[i]);
    Gap all, capped;
    all.build(c,m,1e75);
    capped.build(c,m,28);
    iota(p.begin(),p.end(),0);
    vector<vector<double>> oracle(n,vector<double>(n,1e100));
    double optimum=1e100;
    do{
      double v=0;
      for(int i=0;i<n;++i)v+=c[i][p[i]];
      optimum=min(optimum,v);
      for(int i=0;i<n;++i)oracle[i][p[i]]=min(oracle[i][p[i]],v);
      ++enumerated;
    }while(next_permutation(p.begin(),p.end()));
    for(int i=0;i<n;++i)for(int j=0;j<n;++j){
      double v=oracle[i][m.exit[j]]-optimum;
      assert(abs(v-all.forcing(i,j,1e75))<1e-9);
      assert(abs(min(v,28.0)-capped.forcing(i,j,28))<1e-9);
      truncated+=v>28;
      ++checked;
    }
    return all;
  };
  const auto cycle=verify({{0,1,30},{30,0,1},{1,30,0}});
  assert(cycle.forcing(0,1,1000)==3);
  assert(cycle.forcing(0,2,1000)==31);
  mt19937 rng(0x2c2012ba);
  for(int t=0;t<640;++t){
    const int n=2+t%7;
    vector<vector<double>> c(n,vector<double>(n));
    for(auto& row:c)
      for(double& x:row)x=(int(rng()%161)-80)/2.0;
    verify(c);
  }
  cout<<checked<<" forced edges matched "<<enumerated
      <<" independent permutations; truncated edges "<<truncated
      <<"; three-cycle fixtures 3 vs 31\n";
}
