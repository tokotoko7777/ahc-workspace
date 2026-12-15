#pragma GCC optimize("O3")
#include "packing.hpp"
int main(){
 ios::sync_with_stdio(false);cin.tie(nullptr);
 int c;cin>>c;
 for(int t=0;t<c;++t){
  int n,want;cin>>n>>want;
  vector<Move> v(n);
  for(auto& m:v)cin>>m.type>>m.i>>m.j>>m.k;
  DAG d(v);Layer old;
  int turns=d.paired(&old);assert(turns==want);
  int lower=d.plain_lb(),window=d.window_lb(turns);
  assert(d.feasible_window_bound(turns));
  PackLog info;auto next=repair(d,old,850,3000,info);
  vector<int> slots(n,-1);
  int ld[R],ls[R];fill_n(ld,R,-1);fill_n(ls,R,-1);
  for(int tt=0;tt<int(next.size());++tt){
    int a=-1,b=-1;assert(!next[tt].empty());
    for(int id:next[tt]){
      assert(0<=id&&id<n&&slots[id]<0);slots[id]=tt;
      assert(v[id].i>a&&v[id].j>b);a=v[id].i;b=v[id].j;
    }
  }
  for(int id=0;id<n;++id){
    int tm=slots[id];
    assert(tm>ld[v[id].i]&&tm>ls[v[id].j]);ld[v[id].i]=ls[v[id].j]=tm;
  }
  cout<<t-1<<','<<n<<','<<turns<<','<<lower<<','<<window<<','<<next.size()<<','<<info.query<<','<<info.passed<<','<<info.nodes<<','<<info.cutoff<<','<<info.saves<<'\n';
 }
}
