#pragma GCC optimize("O3")
#define main ahc054_submission_main
#include "final_solver.cpp"
#undef main

// Count exact integer outcomes by exhaustive hidden-priority order enumeration.
// Deliberately uses a conventional distance-from-destination oracle, unlike the
// first-edge partition in the tested code.
struct Hidden {int order,idx,target;};
struct Tiny {
  Problem p;
  vector<vector<int>> permutations;
  long long worlds=0, qcases=0, observed=0, redirections=0, forks=0, new_targets=0, forecast=0;
  double error=0;
  Tiny(int n,int end) {
    p.n=n;p.start=n/2;p.goal=end;
    p.adj.resize(n*n);p.empty.assign(n*n,1);
    constexpr int y[]{-1,1,0,0},x[]{0,0,-1,1};
    for(int v=0;v<n*n;++v)for(int d=0;d<4;++d){
      int a=v/n+y[d],b=v%n+x[d];
      if(a>=0&&a<n&&b>=0&&b<n)p.adj[v].push_back(a*n+b);
    }
  }
  vector<int> distances(int s,const vector<char>& seen) const {
    vector<int> d(p.n*p.n,-1);d[s]=0;
    deque<int> q{s};
    while(!q.empty()){
      int v=q.front();q.pop_front();
      for(int u:p.adj[v])if(seen[u]!=2&&d[u]<0){q.push_back(u);d[u]=d[v]+1;}
    }
    return d;
  }
  void rays(int v,vector<char>& last,const vector<char>& open) const {
    constexpr int dy[]{-1,1,0,0},dx[]{0,0,-1,1};
    for(int d=0;d<4;++d){
      int y=v/p.n+dy[d],x=v%p.n+dx[d];
      while(y>=0&&y<p.n&&x>=0&&x<p.n){
        int u=y*p.n+x;
        last[u]=open[u]?1:2;
        if(!open[u])break;
        y+=dy[d];x+=dx[d];
      }
    }
  }
  void recurse(int pos,vector<char> view,const vector<char>& open,Posterior b,
               vector<Hidden> states,int turn){
    if(pos==p.goal)return;
    assert(turn<200);
    rays(pos,view,open);
    ++observed;
    vector<int> tally(p.n*p.n),dt(p.n*p.n),first(p.n*p.n,-1);
    vector<vector<Hidden>> choices(p.n*p.n);
    auto reachable=distances(pos,view);
    for(int u=0;u<p.n*p.n;++u)if(reachable[u]>=0&&u!=pos){
      auto from=distances(u,view);
      for(int v:p.adj[pos])if(from[v]>=0&&from[v]+1==from[pos]){first[u]=v;break;}
      assert(first[u]>=0);
    }
    worlds+=states.size();
    for(auto h:states){
      int u=h.target;
      if(view[p.goal])u=p.goal;
      else if(u<0||view[u]||reachable[u]<0){
        bool prior_fail=u>=0 && reachable[u]<0;
        const auto& order=permutations[h.order];
        while(h.idx<int(order.size())&&(view[order[h.idx]]||reachable[order[h.idx]]<0))++h.idx;
        assert(h.idx<int(order.size()));
        u=order[h.idx++];++new_targets;redirections+=prior_fail;
      }
      assert(first[u]>=0);
      ++tally[u];++dt[first[u]];
      h.target=u;choices[first[u]].push_back(h);
    }
    int dirs=0;
    for(int v:p.adj[pos]){
      auto pred=b.conditioned(view,pos,p.goal,v,false,false)[0];
      error=max(error,abs(pred-double(dt[v])/states.size()));
      ++forecast;
      if(dt[v])++dirs;
    }
    forks+=dirs>=2;
    b.conditioned(view,pos,p.goal,-1,false,true);
    for(int u=0;u<p.n*p.n;++u){
      error=max(error,abs(b.mass[u]-double(tally[u])/states.size()));
      ++qcases;
      if(tally[u])assert(b.prediction[u]==first[u]);
    }
    for(int v:p.adj[pos])if(!choices[v].empty()){
      Posterior next=b;next.observe(v);assert(next.zero==0);
      recurse(v,view,open,move(next),move(choices[v]),turn+1);
    }
  }
  void run(uint32_t mask){
    vector<char> open(p.n*p.n),partial(p.n*p.n),true_state(p.n*p.n);
    for(int u=0;u<p.n*p.n;++u)open[u]=mask>>u&1,true_state[u]=open[u]?1:2;
    if(!open[p.start]||!open[p.goal]||distances(p.start,true_state)[p.goal]<0)return;
    partial[p.start]=1;
    vector<Hidden> all;all.reserve(permutations.size());
    for(int i=0;i<int(permutations.size());++i)all.push_back({i,0,-1});
    recurse(p.start,partial,open,Posterior(p),move(all),0);
  }
};
int main(){
  long long worlds=0, cases=0, obs=0, redraw=0, forks=0, newt=0, forecast=0;
  double err=0;
  // Several targets and static masks avoid relying on one tie geometry. The
  // entered prefix of each permutation remains hidden from the code under test.
  for(int goal:{0,2,3,5,6,7,8}){
    Tiny t(3,goal);
    vector<int> a;for(int i=0;i<9;++i)if(i!=t.p.start)a.push_back(i);
    do{t.permutations.push_back(a);}while(next_permutation(a.begin(),a.end()));
    std::mt19937 rnd(61033u+goal);
    t.run(511);
    for(int i=0;i<12;++i)t.run(rnd()%512);
    worlds+=t.worlds;cases+=t.qcases;obs+=t.observed;redraw+=t.redirections;
    forks+=t.forks;newt+=t.new_targets;forecast+=t.forecast;
    err=max(err,t.error);
  }
  cout<<"Exact integer-permutation states "<<worlds<<"; public prefixes "<<obs
      <<"; target probabilities "<<cases<<"; direction probabilities "<<forecast
      <<"; belief forks "<<forks<<"; unreachable target reassignments "<<redraw
      <<"; new random draws "<<newt<<"; maximum abs error "<<setprecision(16)<<err<<'\n';
  assert(worlds>100000&&forks>=4&&redraw>0&&newt>100000&&err<1e-11);
}
