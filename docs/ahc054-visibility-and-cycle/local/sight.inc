#ifndef AHC054_SIGHT
#define AHC054_SIGHT 3
#endif
#ifndef AHC054_SIGHT_BUDGET_MS
#define AHC054_SIGHT_BUDGET_MS 1325
#endif
#ifndef AHC054_SIGHT_EPOCHS
#define AHC054_SIGHT_EPOCHS 10
#endif
namespace sight54 {
constexpr int INF=1<<24;
struct Clear {
  vector<int> d, par, fifo;
  explicit Clear(int n):d(n),par(n),fifo(n){}
  // Full physical, not the adventurer's provisional reachability.
  template<class IsOpen>
  int run(const Problem& p, int from, IsOpen allowed, int to=-1) {
    fill(d.begin(),d.end(),-1);
    assert(allowed(from));
    int tail=1;fifo[0]=from;d[from]=0;par[from]=from;
    for(int i=0;i<tail;++i){
      int v=fifo[i];
      if(v==to)break;
      for(int u:p.adj[v])if(d[u]<0 && allowed(u)){
        d[u]=d[v]+1;par[u]=v;fifo[tail++]=u;
      }
    }
    return to<0?tail:d[to];
  }
};
static vector<char> factory(Problem& p,Clock::time_point begin) {
  vector<vector<int>> alternate;
  vector<vector<char>> bank;
  auto spine=flat_trail(p,begin+chrono::milliseconds(280),30,AHC054_MULTI?&alternate:nullptr);
  vector<char> base(p.n*p.n);
  for(int v:spine)base[v]=1;
  p.spurs(spine,base);
  fold54::Report meta;
  return fold54::choose(p,spine,base,begin+chrono::milliseconds(AHC054_PLAN_MS),
                       meta,&bank,AHC054_MULTI?&alternate:nullptr);
}
struct Metrics {
  int turns=0, visible=0, no_cut=0, no_bypass=0, kept=0, lower_gain=0, cutover=0;
  int candidates=0, first=-1, lo=0, hi=0, grew=0, early=0, attempts=0, bounded=0;
};
struct Engine {
  Problem& p;
  int n,z;
  vector<char> wall,seen,plan,candidate,avail;
  vector<int> touch,hops,q,dock;
  Clear check,origin;
  PublicBfs public_bfs;
  vector<int> actual_goal_dist,pending;
  int track_start=-1,prev_pos=-1;
  mt19937 rng{1560237197};
  Metrics met;
  vector<char> after_rays(int pos,const vector<char>& old,const vector<char>& a) const {
    auto buf=old;
    const int y0=pos/n,x0=pos%n;
    constexpr int dy[]={-1,1,0,0},dx[]={0,0,-1,1};
    for(int d=0;d<4;++d)
      for(int y=y0+dy[d],x=x0+dx[d];0<=y&&y<n&&0<=x&&x<n;y+=dy[d],x+=dx[d]){
        int u=y*n+x;buf[u]=a[u]?1:2;
        if(!a[u])break;
      }
    return buf;
  }
  struct Projection {
    vector<char> visible;
    array<vector<int>,4> by_dir;
  };
  Projection project(int pos,const vector<char>& visible,const vector<int>& before) {
    // before.empty() means unrestricted or uninitialised, not zero support.
    Projection ans;
    ans.visible=after_rays(pos,visible,plan);
    if(ans.visible[p.goal]==1)return ans;
    int reach=public_bfs.run(pos,ans.visible);
    const bool refill=before.empty()||any_of(before.begin(),before.end(),[&](int u){
      return ans.visible[u]||public_bfs.tag[u]!=public_bfs.stamp;
    });
    const auto add=[&](int u) {
      const int edge=public_bfs.first[u];
      auto it=find(p.adj[pos].begin(),p.adj[pos].end(),edge);
      assert(it!=p.adj[pos].end() && plan[edge]);
      ans.by_dir[it-p.adj[pos].begin()].push_back(u);
    };
    if(refill){
      for(int i=1;i<reach;++i){
        int u=public_bfs.queue[i];
        if(!ans.visible[u])add(u);
      }
    }else for(int u:before)add(u);
    return ans;
  }
  int horizon(int pos,const vector<char>& known,const vector<int>& before,int depth,int& nodes,
              Clock::time_point until){
    const int r=goal_ray(pos,plan);
    if(r)return r;
    if(depth<=0 || nodes<=0 || actual_goal_dist[pos]>depth+n-1 || Clock::now()>=until)return INF;
    --nodes;
    auto projected=project(pos,known,before);
    array<int,4> order{0,1,2,3};
    const int count=p.adj[pos].size();
    sort(order.begin(),order.begin()+count,[&](int a,int b){
      return actual_goal_dist[p.adj[pos][a]]>actual_goal_dist[p.adj[pos][b]];
    });
    int U=0;
    for(int i=0;i<count;++i){
      int j=order[i];
      auto& part=projected.by_dir[j];
      if(part.empty())continue;
      int next=p.adj[pos][j];
      int m=horizon(next,projected.visible,part,depth-1,nodes,until);
      if(m==INF)return INF;
      U=max(U,m+1);
    }
    assert(U>0);
    return U;
  }
  void reset_dist() {
    origin.run(p,p.goal,[&](int v){return plan[v];});
    actual_goal_dist=origin.d;
  }
  void update_from_previous(int pos){
    pending.clear();
    if(track_start>=0){
      auto it=find(p.adj[prev_pos].begin(),p.adj[prev_pos].end(),pos);
      assert(it!=p.adj[prev_pos].end());
      pending.swap(prev.by_dir[it-p.adj[prev_pos].begin()]);
      // Keeping every possible destination is exact whenever this is not an
      // initialisation; a conservative reset also cannot remove a true one.
      if(pending.empty())track_start=-1;
    }
    if(actual_goal_dist[pos]>45){track_start=-1;pending.clear();}
  }
  void remember(int pos){
    if(actual_goal_dist[pos]>45){track_start=-1;return;}
    if(track_start<0)track_start=met.turns;
    prev=project(pos,seen,pending);
    prev_pos=pos;
  }
  Projection prev;
  explicit Engine(Problem& p_, vector<char> a)
    :p(p_),n(p.n),z(n*n),wall(z),seen(z),plan(move(a)),
     candidate(z),avail(z),touch(z),hops(z),q(z),check(z),origin(z),public_bfs(p) {seen[p.start]=1;if(AHC054_SIGHT>=4)reset_dist();}
  int direction_step(int u,int v) const {
    if(u==v)return 0;
    if(u/n==v/n)return u<v?1:-1;
    if(u%n==v%n)return u<v?n:-n;
    return 0;
  }
  int goal_ray(int v,const vector<char>& open) const {
    int dv=direction_step(v,p.goal);
    if(!dv)return 0;
    int length=0;
    for(int w=v+dv;;w+=dv){
      if(!open[w])return 0;
      ++length;
      if(w==p.goal)return length;
    }
  }
  vector<int> to_plant(int pos,bool all){
    vector<int> add;
    auto is_new_tree=[&](int v){return p.empty[v]&&!seen[v]&&!wall[v]&&!plan[v];};
    if(all){
      for(int v=0;v<z;++v)if(is_new_tree(v))add.push_back(v);
    }else{
      const int y0=pos/n,x0=pos%n;
      constexpr int dy[]={-1,1,0,0},dx[]={0,0,-1,1};
      for(int d=0;d<4;++d){
        for(int y=y0+dy[d],x=x0+dx[d];0<=y&&y<n&&0<=x&&x<n;y+=dy[d],x+=dx[d]){
          int v=y*n+x;
          if(plan[v])continue;
          if(is_new_tree(v))add.push_back(v);
          break;
        }
      }
    }
    for(int v:add)wall[v]=1;
    return add;
  }
  void observe(int v){
    assert(0<=v && v<z);
    char type=p.empty[v]&&!wall[v]?1:2;
    assert(!seen[v]||seen[v]==type);
    assert(bool(plan[v])==(type==1));
    seen[v]=type;
  }
  // Build an attached induced path backwards from a flower not already
  // adjacent to any mandatory cell. The known-open component is retained.
  void grow(int cut, int epoch, int pos, int L, int& best,vector<char>& choice,Clock::time_point until){
    vector<char> free=avail;
    for(int v=0;v<z;++v)if(seen[v]==1)free[v]=0;
    if(cut>=0)free[cut]=0;
    // Different terminal subsets expose short versus long real known paths.
    if(dock.empty())return;
    const int maxd=dock.back();
    int lo=0,hi=INF;
    if(epoch%5==1)lo=maxd/3;
    if(epoch%5==2)lo=maxd/2;
    if(epoch%5==3)lo=maxd*2/3;
    if(epoch%5==4)hi=max(2,maxd/2);
    for(int v=0;v<z;++v)if(touch[v]!=INF && !(lo<=touch[v]&&touch[v]<=hi))free[v]=0;
    vector<int> path;
    path.reserve(z/2);
    path.push_back(p.goal);
    int v=p.goal, heading=0;
    for(int iter=0;iter<z;++iter){
      if((iter&15)==0&&Clock::now()>=until)return;
      array<int,4> options{};
      int count=0;
      for(int u:p.adj[v])if(free[u])options[count++]=u;
      free[v]=0;
      bool terminal=false;
      for(int j=0;j<count;++j){
        int u=options[j];
        // At most one additional exposed attachment belongs to the path.
        if(touch[u]!=INF && touch[u]+int(path.size())>best){
          candidate.assign(z,0);
          for(int w=0;w<z;++w)candidate[w]=seen[w]==1;
          for(int w:path)candidate[w]=1;
          candidate[u]=1;
          int actual=check.run(p,pos,[&](int w){return candidate[w];},p.goal);
          assert(actual==touch[u]+int(path.size()));
          best=actual;choice=candidate;terminal=true;
          ++met.candidates;
          ++met.grew;
        }
        free[u]=0;
      }
      if(!count)return;
      // Flood only cells still usable for future extension. In the trials
      // with near-exit bias we still never retain two attachment cells.
      fill(hops.begin(),hops.end(),-1);
      int tail=0;
      for(int u=0;u<z;++u)if(free[u]&&touch[u]<INF){
        hops[u]=0;q[tail++]=u;
      }
      for(int i=0;i<tail;++i){
        int a=q[i];
        for(int b:p.adj[a])if(free[b]&&hops[b]<0){
          hops[b]=hops[a]+1;q[tail++]=b;
        }
      }
      int selected=-1,high=INT_MIN;
      for(int j=0;j<count;++j){
        const int u=options[j];
        if(touch[u]!=INF)continue;
        int cnt=0,h=INF;
        for(int a:p.adj[u])if(hops[a]>=0){
          h=min(h,hops[a]);++cnt;
        }
        if(!cnt)continue;
        const int value=(epoch%2?8:13)*h-18*cnt
                       +(epoch%4<2?35:-12)*((u-v)==heading)
                       +int(rng()%71);
        if(value>high){high=value;selected=u;}
      }
      if(selected<0 || (epoch%5==4&&terminal&&int(path.size())>p.n))return;
      heading=selected-v;
      v=selected;free[v]=1;path.push_back(v);
    }
  }
  bool intercept(int pos,int L,Clock::time_point until,bool early=false,int depth=0){
    if(!early)++met.visible;
    vector<int> cuts;
    if(early){
      check.run(p,p.goal,[&](int v){return plan[v];},pos);
      for(int v=pos;v!=p.goal;v=check.par[v])if(!seen[v])cuts.push_back(v);
      // Usually more than one short old route-parity obstruction tested.
      cuts.push_back(-1);
    }else{
      const int dv=direction_step(pos,p.goal);
      assert(L>=1&&dv);
      for(int v=pos+dv;v!=p.goal;v+=dv)if(!seen[v]){assert(plan[v]&&p.empty[v]&&!wall[v]);cuts.push_back(v);}
      if(cuts.empty()){++met.no_cut;return false;}
    }
    for(int v=0;v<z;++v)avail[v]=p.empty[v]&&!wall[v];
    vector<char> winner;
    int best=L;
    bool has_bypass=false;
    for(int q0:cuts){
      const int d=check.run(p,pos,[&](int v){return avail[v]&&v!=q0;},p.goal);
      if(d>=0)has_bypass=true;
      if(d<=L)continue;
      if(d<=best)continue;
      candidate.assign(z,0);
      for(int v=0;v<z;++v)candidate[v]=seen[v]==1;
      for(int v=p.goal;v!=pos;v=check.par[v])candidate[v]=1;
      candidate[pos]=1;
      best=d;winner=candidate;++met.candidates;
    }
    if(!has_bypass){++met.no_bypass;return false;}
    if constexpr (AHC054_SIGHT>=3){
      origin.run(p,pos,[&](int v){return seen[v]==1;});
      fill(touch.begin(),touch.end(),INF);
      dock.clear();
      for(int v=0;v<z;++v)if(avail[v]&&!seen[v]){
        for(int u:p.adj[v])if(origin.d[u]>=0)touch[v]=min(touch[v],origin.d[u]+1);
        if(touch[v]<INF) dock.push_back(touch[v]);
      }
      sort(dock.begin(),dock.end());
      if(touch[p.goal]<INF && touch[p.goal]>best){
        candidate.assign(z,0);
        for(int v=0;v<z;++v)candidate[v]=seen[v]==1;
        candidate[p.goal]=1;
        best=touch[p.goal];winner=candidate;++met.candidates;
      }
      // If the flower touches known open terrain, that connection is an
      // unconditional upper bound on the physical shortest-path objective.
      if(touch[p.goal]==INF){
        for(int i=0;i<AHC054_SIGHT_EPOCHS&&Clock::now()<until;++i){
          const int cut=i%3==0?cuts.front():(i%3==1?cuts.back():cuts[rng()%cuts.size()]);
          grow(cut,i,pos,L,best,winner,until);
        }
      }
    }
    if(winner.empty())return false;
    for(int v=0;v<z;++v){
      assert(!winner[v]||avail[v]);
      assert(!seen[v] || bool(winner[v])==(seen[v]==1));
    }
    int actual=check.run(p,pos,[&](int v){return winner[v];},p.goal);
    assert(actual==best && actual>L && !goal_ray(pos,winner));
    // True observed open cells include the visit prefix, hence every
    // certified current->goal route also keeps start->goal connected.
    assert(check.run(p,p.start,[&](int v){return winner[v];},p.goal)>=0);
    plan.swap(winner);
    if(AHC054_SIGHT>=4)reset_dist();
    if(early)++met.early;
    if(met.first<0)met.first=met.turns;
    ++met.kept;met.lower_gain+=actual-L;met.lo+=L;met.hi+=actual;
#ifdef AHC054_SIGHT_WITNESS
    cerr<<"CERT "<<met.turns<<' '<<pos<<' '<<L<<' '<<actual<<' '<<(early?depth:0)<<' '<<(early&&AHC054_SIGHT>=5?track_start:-1)<<' ';
    for(char open:plan)cerr<<char('0'+open);
    cerr<<'\n';
#endif
    return true;
  }
};
static int act(Clock::time_point begin){
  ios::sync_with_stdio(false);cin.tie(nullptr);
  Problem p;p.read();
#ifdef AHC054_SIGHT_SNAPSHOT
  auto snapshot=factory(p,begin);
  for(char v:snapshot)cout<<char('0'+v);cout<<'\n';
  return 0;
#endif
  vector<char> plan;
#ifdef AHC054_SIGHT_WITNESS
  // Test only: all arms replay a cached baseline chosen using public board
  // data. No tape, case number or benchmark data enter the actual solver.
  if(const char* f=getenv("AHC054_CACHED_PLAN")){
    string s;ifstream from(f);if(!(from>>s)||s.size()!=size_t(p.n*p.n))abort();
    for(char c:s){assert(c=='0'||c=='1');plan.push_back(c=='1');}
  }
#endif
  if(plan.empty())plan=factory(p,begin);
  Engine e(p,move(plan));
  const auto cutoff=begin+chrono::milliseconds(AHC054_SIGHT_BUDGET_MS);
  bool finishing=false;
  for(int y,x,k;cin>>y>>x>>k;){
    int pos=y*p.n+x;
    for(int i=0,a,b;i<k;++i){cin>>a>>b;e.observe(a*p.n+b);}
    if(pos==p.goal)break;
    if(finishing){cout<<"-1\n"<<flush;break;}
    assert(e.seen[pos]==1 && e.plan[pos]);
    bool finish=AHC054_SIGHT==0;
    if(Clock::now()>=cutoff){finish=true;++e.met.cutover;}
    if(AHC054_SIGHT>=5&&!finish)e.update_from_previous(pos);
    if(!finish && AHC054_SIGHT>=2){
      if(e.seen[p.goal])finish=true;
      else if(int L=e.goal_ray(pos,e.plan);L>0){
        const auto until=min(cutoff,Clock::now()+chrono::milliseconds(62));
        if(!e.intercept(pos,L,until))finish=true;
      }else if(AHC054_SIGHT>=4 && e.actual_goal_dist[pos]<=45){
        const int H=AHC054_SIGHT>=5?19:1;
        bool consider=AHC054_SIGHT>=5;
        if(!consider)for(int v:p.adj[pos])if(e.plan[v]&&e.goal_ray(v,e.plan))consider=true;
        if(consider){
          ++e.met.attempts;
          int nodes=AHC054_SIGHT>=5?54:8;
          const auto bound_time=min(cutoff,Clock::now()+chrono::milliseconds(4));
          int U=e.horizon(pos,e.seen,e.pending,H,nodes,bound_time);
          if(U<INF){
            ++e.met.bounded;
            const auto until=min(cutoff,Clock::now()+chrono::milliseconds(62));
            e.intercept(pos,U,until,true,H);
          }
        }
      }
    }
    if(AHC054_SIGHT>=5&&!finish)e.remember(pos);
    output_action(p,e.to_plant(pos,finish));
    finishing=finish;
    ++e.met.turns;
  }
#ifdef AHC054_SIGHT_WITNESS
  auto& m=e.met;
  cerr<<"SIGHT "<<m.turns<<' '<<m.visible<<' '<<m.no_cut<<' '<<m.no_bypass<<' '<<m.kept<<' '
      <<m.lower_gain<<' '<<m.cutover<<' '<<m.candidates<<' '<<m.first<<' '<<m.lo<<' '<<m.hi<<' '<<m.grew<<' '<<m.early<<' '<<m.attempts<<' '<<m.bounded<<'\n';
#endif
  return 0;
}
}
int main(){return sight54::act(Clock::now());}
