#define AHC025_CERT_TEST
#include "engine-fused.cpp"
int main(){
 std::mt19937 rng(318083);
 int checks=0,cmpCount=0;long long positions=0,missing=0,spurious=0;
 for(int test=0;test<2500;++test){
  const int n=12+rng()%67,m=n/2;
  std::vector<int> ids(n),w(n);std::iota(ids.begin(),ids.end(),0);w=ids;
  std::shuffle(w.begin(),w.end(),rng);
  forest025::RankGraph g(n),p(n);
  auto cmp=[&](int a,int b){++cmpCount;return w[a]>w[b]?1:-1;};
  const int c=m-1+rng()%n;
  std::vector<forest025::TournamentData> old;
  for(int j=0;j<2;++j){
   const int l=n*j/2,r=n*(j+1)/2;
   old.push_back(forest025::topTree(std::vector<int>(ids.begin()+l,ids.begin()+r),std::max(c,r-l-1),g,cmp));
  }
  const auto next=fuse25::run(old,g,1+rng()%std::max(2,n/2),cmp,test%3+1);
  for(int x:next.frontier)for(int y:next.child[x])p.edge(x,y);
  for(int x:next.best){for(int y:next.frontier)p.edge(x,y);}
  for(int j=0;j<int(next.best.size());++j)for(int k=j+1;k<int(next.best.size());++k)p.edge(next.best[j],next.best[k]);
  for(int i=0;i<n;++i)for(int j=0;j<n;++j){
    const bool real=g.ge(i,j),tree=p.ge(i,j);
    missing+=real&&!tree;spurious+=tree&&!real;++positions;
    if(tree)assert(w[i]>=w[j]);
  }
  assert(std::set<int>(next.frontier.begin(),next.frontier.end()).size()==next.frontier.size());
  ++checks;
 }
 std::cout<<checks<<" complete trees, "<<cmpCount<<" genuine comparisons, "<<positions
          <<" entries, "<<missing<<" known relations missing, "<<spurious<<" spurious\n";
}
