#define AHC022_NO_MAIN
#define AHC022_FAST_GAP 1
#include "candidate.cpp"
int main(){
 mt19937 rng(20261215);
 int tests=0,edges=0;
 double error=0;
 static double dist[100][100];
 for(int t=0;t<600;++t){
  int n=(t%8==0 ? 100:2+rng()%43),k=2+rng()%8;
  vector c(n,vector<double>(n));
  for(int i=0;i<n;++i)for(int j=0;j<n;++j)
   c[i][j]=i==j?0.0: ((i%k==j%k || rng()%23==0)?(rng()%400)*0.125:28.125+rng()%20);
  auto m=cycle_rebuild::solve(c);
  cycle_rebuild::Gap g;g.build(c,m,28);
  for(int i=0;i<n;++i)for(int j=0;j<n;++j)dist[i][j]=g.reduced[i][j];
  for(int k=0;k<n;++k)for(int i=0;i<n;++i)for(int j=0;j<n;++j)
   dist[i][j]=min(dist[i][j],dist[i][k]+dist[k][j]);
  for(int i=0;i<n;++i)for(int j=0;j<n;++j){
   const double want=min(28.,g.reduced[i][j]+dist[j][i]);
   error=max(error,abs(want-g.forcing(i,j,28)));
   assert(error==0);++edges;
  }
  ++tests;
 }
 cout<<"SCC-capped closure vs full matrix: "<<tests<<" graphs, "<<edges<<" weights, max discrepancy "<<error<<'\n';
}
