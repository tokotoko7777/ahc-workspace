// Same all-seed shortest-attachment reconstructor, preserving strict comparisons,
// terminal order and edge ties. Remove hot std::vector/array calls and avoid emitting
// a vector of edges for each cached cost evaluation.
Int fast_wire(const Instance& in,const vector<int>& power,Int cost,vector<int>* witness){
  int required[MAXN],nr=0;
  const int* powers=power.data();
  required[nr++]=0;
  for(int i=1;i<in.n;++i)if(powers[i]>0)required[nr++]=i;
  Int dist_required[MAXN][MAXN];
  const int* next_edge[MAXN];
  const auto* dp=in.dist.data();
  const auto* np=in.next.data();
  for(int v=0;v<in.n;++v){
    const Int* row=dp[v].data();
    auto* wr=dist_required[v];
    next_edge[v]=np[v].data();
    for(int j=0;j<nr;++j)wr[j]=row[required[j]];
  }
  const Edge* edges=in.edges.data();
  int stamp[300]{},used[300];
  Int dist_to_tree[MAXN];
  int near[MAXN];
  unsigned char on[MAXN];
  for(int seed=0;seed<nr;++seed){
    for(int i=0;i<in.n;++i)on[i]=0;
    for(int j=0;j<nr;++j)dist_to_tree[j]=INF,near[j]=-1;
    auto attach=[&](int v) __attribute__((always_inline)) {
      if(on[v])return;
      on[v]=1;
      const Int* row=dist_required[v];
      for(int j=0;j<nr;++j)if(row[j]<dist_to_tree[j])dist_to_tree[j]=row[j],near[j]=v;
    };
    attach(required[seed]);
    Int length=0;int nused=0;
    const int mark=seed+1;
    while(length<cost){
      int k=-1;Int d=INF;
      for(int j=0;j<nr;++j)if(!on[required[j]]&&dist_to_tree[j]<d)k=j,d=dist_to_tree[j];
      if(k<0){
        cost=length;
        if(witness){
          auto* w=witness->data();
          for(int i=0;i<in.m;++i)w[i]=0;
          for(int i=0;i<nused;++i)w[used[i]]=1;
        }
        break;
      }
      const int dest=required[k];
      for(int a=near[k];a!=dest;){
        const int e=next_edge[a][dest];
        assert(e>=0&&e<in.m);
        if(stamp[e]!=mark){
          stamp[e]=mark;
          used[nused++]=e;
          length+=edges[e].w;
        }
        a=edges[e].a+edges[e].b-a;
        attach(a);
      }
    }
  }
  return cost;
}
vector<int> steiner(const Instance& in,const vector<int>& p,const vector<int>& baseline,
                    Int cost,Clock::time_point /* stop already checked per outer call */){
  vector<int> result=baseline;
  fast_wire(in,p,cost,&result);
  return result;
}
