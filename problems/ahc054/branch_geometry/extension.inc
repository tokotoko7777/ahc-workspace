#ifndef AHC054_MODE
#define AHC054_MODE 5  // 0 lazy control; 1 uniform+old; 2 posterior+old; 3 posterior; 4 uniform; 5 long/recursive; 6 old-spur portfolio
#endif
#ifndef AHC054_TRACE
#define AHC054_TRACE 0
#endif
#ifndef AHC054_MS
#define AHC054_MS 520
#endif

// Byte-for-byte equivalent 30-start search when neither cutoff fires.
// Fixed sentinel rim keeps bounds checks and a second occupancy lookup
// out of the ~n^2 work in each inner flood.
static vector<int> flat_trail(Problem& p,Clock::time_point cutoff,int epochs=30) {
  constexpr int CAP=42*42;
  const int w=p.n+2, area=w*w;
  int16_t initial[CAP], mask[CAP], dist[CAP];
  int ij[CAP],q[CAP];
  fill_n(initial,area,-2);
  for(int v=0;v<p.n*p.n;++v) {
    ij[v]=(v/p.n+1)*w+(v%p.n+1);
    if(p.empty[v])initial[ij[v]]=-1;
  }
  auto bfs=[&](int source) {
    memcpy(dist,mask,area*sizeof(dist[0]));
    dist[source]=0;q[0]=source;
    int back=1;
    for(int front=0;front<back;++front) {
      const int v=q[front], d=dist[v]+1;
#define AHC054_VISIT(z) if(dist[z]==-1){dist[z]=d;q[back++]=z;}
      AHC054_VISIT(v-w) AHC054_VISIT(v+w) AHC054_VISIT(v-1) AHC054_VISIT(v+1)
#undef AHC054_VISIT
    }
  };
  MaskedBfsWorkspace initial_bfs(p.n*p.n);
  initial_bfs.run(p.adj,p.goal,[&](int v){return p.empty[v];});
  auto best=p.route(p.start,initial_bfs);
  assert(!best.empty());
  vector<int> current;current.reserve(p.n*p.n);
  for(int epoch=0;epoch<epochs&&Clock::now()<cutoff;++epoch) {
    memcpy(mask,initial,area*sizeof(mask[0]));
    const bool reverse=epoch%3==1;
    const int target=reverse?p.start:p.goal;
    int tail=reverse?p.goal:p.start, heading=-1;
    current.clear();current.push_back(tail);
    while(tail!=target) {
      if((current.size()&31)==0&&Clock::now()>=cutoff)break;
      int opt[4],num=0;
      for(int v:p.adj[tail])if(mask[ij[v]]<0&&mask[ij[v]]!=-2)opt[num++]=v;
      if(find(opt,opt+num,target)!=opt+num){current.push_back(target);tail=target;break;}
      mask[ij[tail]]=-2;
      for(int i=0;i<num;++i)mask[ij[opt[i]]]=-2;
      bfs(ij[target]);
      int pick=-1,best_q=INT_MIN;
      for(int i=0;i<num;++i) {
        const int v=opt[i],vv=ij[v];
        const int a=dist[vv-w],b=dist[vv+w],c=dist[vv-1],d=dist[vv+1];
        int degree=(a>=0)+(b>=0)+(c>=0)+(d>=0);
        if(!degree)continue;
        const int shortest=1+min({a<0?INT_MAX:a,b<0?INT_MAX:b,c<0?INT_MAX:c,d<0?INT_MAX:d});
        const int score=(epoch%4==0?11:6)*shortest-18*degree
            +(epoch%4<2?40:-5)*((v-tail)==heading)+int(p.rng()%78);
        if(score>best_q){best_q=score;pick=v;}
      }
      if(pick<0)break;
      heading=pick-tail;tail=pick;mask[ij[tail]]=-1;current.push_back(tail);
    }
    if(tail==target&&current.size()>best.size()){
      if(reverse)ranges::reverse(current);
      best=current;
    }
  }
  return best;
}

// The first-edge partition of every BFS-reachable hypothetical target.
// An ordinary FIFO in the official direction order gives the correct tie-break
// only at the root; thereafter keep the first inherited edge.
struct PublicBfs {
  const Problem& p;
  vector<int> queue, first, tag;
  int stamp=0;
  explicit PublicBfs(const Problem& p):p(p),queue(p.n*p.n),first(p.n*p.n),tag(p.n*p.n) {}
  int run(int pos,const vector<char>& know) {
    ++stamp;
    queue[0]=pos; tag[pos]=stamp; first[pos]=-1;
    int tail=1;
    for(int i=0;i<tail;++i) {
      int v=queue[i];
      for(int u:p.adj[v]) if(tag[u]!=stamp && know[u]!=2) {
        tag[u]=stamp;first[u]=i?first[v]:u;queue[tail++]=u;
      }
    }
    return tail;
  }
};
struct Posterior {
  PublicBfs bfs;
  vector<double> mass;
  vector<int> prediction;
  int zero=0;
  explicit Posterior(const Problem& p):bfs(p),mass(p.n*p.n),prediction(p.n*p.n,-1) {}
  array<double,5> conditioned(const vector<char>& visible,int pos,int goal,int cand=-1,
                               bool uniform=false,bool update=false) {
    int reaches=bfs.run(pos,visible);
    if(visible[goal]==1) {
      if(update) {
        ranges::fill(mass,0);mass[goal]=1;
        prediction[goal]=bfs.first[goal];
      }
      double yes=bfs.first[goal]==cand;
      return {yes,yes,1,0,0};
    }
    double survive=0, branch=0;
    int eligible=0, entrances=0;
    for(int k=1;k<reaches;++k) {
      const int u=bfs.queue[k];
      if(visible[u])continue;
      ++eligible;
      survive+=mass[u];
      if(bfs.first[u]==cand){branch+=mass[u];++entrances;}
    }
    if(!eligible)return {0,0,0,0,0};
    const double refill=max(0.0,1.0-survive)/eligible;
    if(update) for(int u=0;u<int(mass.size());++u) {
      if(bfs.tag[u]==bfs.stamp&&!visible[u]) {
        mass[u]+=refill;prediction[u]=bfs.first[u];
      } else mass[u]=0;
    }
    const double uprob=double(entrances)/eligible;
    return {uniform?uprob:branch+refill*entrances,uprob,survive,double(eligible),refill};
  }
  void observe(int next) {
    double keep=0;
    for(int u=0;u<int(mass.size());++u)
      if(prediction[u]!=next)mass[u]=0;else keep+=mass[u];
    if(keep<=0){ranges::fill(mass,0);++zero;return;}
    for(auto& prob:mass)prob/=keep;
  }
};

struct Setter {
  const Problem& p;
  vector<char> saved, plant, know;
  vector<char> temp_know;
  vector<int> trial;
  int n2;
  explicit Setter(const Problem& p,vector<char> saved):p(p),saved(move(saved)),plant(p.n*p.n),
      know(p.n*p.n),temp_know(p.n*p.n),n2(p.n*p.n){know[p.start]=1;}
  bool valid(int v) const {return p.empty[v]&&!plant[v]&&!saved[v]&&!know[v];}
  vector<int> chain(int anchor,int root,int style,int maxlen) {
    if(!valid(root))return {};
    auto links=[&](int v){int c=0;for(int u:p.adj[v])c+=saved[u]!=0;return c;};
    if(links(root)!=1)return {};
    vector<int> path{root};
    saved[root]=1;
    int last=anchor;
    bool bent=false;
    while(int(path.size())<maxlen) {
      int tail=path.back(), nxt=-1, best=INT_MIN;
      for(int u:p.adj[tail])if(valid(u)&&links(u)==1) {
        int ext=0, second=0;
        for(int v:p.adj[u])if(valid(v)&&links(v)==0) {
          ++ext;
          for(int z:p.adj[v])if(z!=u&&valid(z)&&links(z)==0)++second;
        }
        const int turn=(u-tail)!=(tail-last);
        const int ty=abs(u/p.n-p.goal/p.n), tx=abs(u%p.n-p.goal%p.n);
        int val=(style%2?8:14)*ext+second+(turn&&!bent?28:(style%2?6:1)*turn)
            +((style%3==0)?(ty+tx)/3:0);
        if(style>=2) {
          uint32_t v=uint32_t(u)*0x9e3779b9u^uint32_t(tail)*0x85ebca6bu^uint32_t(style)*0x27d4eb2fu;
          v^=v>>16;v*=0x45d9f3bu;v^=v>>16;val+=int(v%19);
        }
        if(val>best){best=val;nxt=u;}
      }
      if(nxt<0)break;
      bent|=(nxt-tail)!=(tail-last);
      last=tail;saved[nxt]=1;path.push_back(nxt);
    }
    for(int v:path)saved[v]=0;
    if(!bent||path.size()<4)path.clear();
    return path;
  }
  void rays(int pos,vector<char>& view,vector<int>& placements) const {
    const int y0=pos/p.n,x0=pos%p.n;
    constexpr int dy[]{-1,1,0,0},dx[]{0,0,-1,1};
    for(int d=0;d<4;++d) {
      for(int y=y0+dy[d],x=x0+dx[d];0<=y&&y<p.n&&0<=x&&x<p.n;y+=dy[d],x+=dx[d]){
        const int u=y*p.n+x;
        // All non-reserved empties will snap shut immediately before first view.
        if(saved[u]){view[u]=1;continue;}
        if(p.empty[u]&&!plant[u]) {
          assert(!know[u]);placements.push_back(u);
        }
        view[u]=2;break;
      }
    }
  }
  vector<int> freeze() const {
    vector<int> placements;
    for(int u=0;u<n2;++u)if(valid(u))placements.push_back(u);
    return placements;
  }
};
static void output_action(const Problem& p,const vector<int>& blockers) {
  cout<<blockers.size();
  for(int v:blockers)cout<<' '<<v/p.n<<' '<<v%p.n;
  cout<<'\n'<<flush;
}

// The offline portfolio uses only artificial priority permutations.
// Cache tentative BFS while the target and known wall mask are unchanged.
struct Fictional {
  static constexpr int CAP=42*42;
  const Problem& p;
  int w,area,start,goal;
  int16_t dist[CAP],q[CAP],blocked[CAP],pad[CAP];
  char known[CAP],open[CAP];
  array<int,4> delta;
  explicit Fictional(const Problem& p):p(p),w(p.n+2),area(w*w),delta{-w,w,-1,1} {
    for(int u=0;u<p.n*p.n;++u)pad[u]=(u/p.n+1)*w+(u%p.n+1);
    start=pad[p.start];goal=pad[p.goal];
  }
  void from(int dest) {
    memcpy(dist,blocked,area*sizeof(dist[0]));
    dist[dest]=0;q[0]=dest;
    int tail=1;
    for(int i=0;i<tail;++i) {
      int v=q[i],d=dist[v]+1;
#define AHC054_FIC(z) if(dist[z]==-1){dist[z]=d;q[tail++]=z;}
      AHC054_FIC(v-w) AHC054_FIC(v+w) AHC054_FIC(v-1) AHC054_FIC(v+1)
#undef AHC054_FIC
    }
  }
  int evaluate(const vector<char>& cells,const vector<int>& order,Clock::time_point deadline) {
    fill_n(known,area,3);fill_n(blocked,area,-2);fill_n(open,area,0);
    for(int i=0;i<p.n*p.n;++i){known[pad[i]]=0;blocked[pad[i]]=-1;open[pad[i]]=cells[i];}
    known[start]=1;
    int pos=start,target=-1,at=0;
    for(int step=0;step<60000;++step) {
      if(pos==goal)return step;
      if(step%64==0&&Clock::now()>=deadline)return -1;
      bool changed=false;
      for(int dv:delta)for(int u=pos+dv;known[u]!=3;u+=dv) {
        if(open[u])known[u]=1;
        else {if(known[u]!=2){changed=true;known[u]=2;blocked[u]=-2;}break;}
      }
      if(known[goal]){
        if(changed||target!=goal){target=goal;from(target);}
      } else {
        if(changed&&target>=0)from(target);
        if(target<0||known[target]||dist[pos]<0) {
          from(pos);
          while(at<int(order.size())&&(known[pad[order[at]]]||dist[pad[order[at]]]<0))++at;
          if(at==int(order.size()))return -2;
          target=pad[order[at++]];from(target);
        }
      }
      int next=-1,d=INT_MAX;
      for(int dv:delta) {
        const int u=pos+dv;
        if(dist[u]>=0&&dist[u]<d)d=dist[next=u];
      }
      if(next<0||!open[next]||d>=dist[pos])return -2;
      pos=next;
    }
    return -1;
  }
};

static vector<char> static_portfolio(Problem& p, const vector<int>& spine, vector<char> base,
                                     Clock::time_point deadline, int& tested, int& simulated, bool long_branches) {
  vector<vector<int>> scenarios(5,vector<int>(p.n*p.n));
  mt19937 rnd{54781319};
  for(auto& q:scenarios){
    iota(q.begin(),q.end(),0);q.erase(q.begin()+p.start);shuffle(q.begin(),q.end(),rnd);
  }
  Fictional sim(p);
  auto score=[&](const vector<char>& board,int beg,int end) {
    int val=0;
    for(int i=beg;i<end;++i){int s=sim.evaluate(board,scenarios[i],deadline);if(s<0)return -1;val+=s;++simulated;}
    return val;
  };
  // Construct long branches in both traversal orders with exactly the same
  // frozen spine. Variant 0 also tests the unchanged older short-spur board.
  vector<pair<int,vector<char>>> selection;
  int b=score(base,0,2);
  if(b<0)return base;
  selection.emplace_back(b,base);
  for(int it=1;it<=8&&Clock::now()<deadline;++it) {
    Setter w(p,vector<char>(base.size()));
    for(int v:spine)w.saved[v]=1;
    vector<int> nodes=spine;
    if(it%2)ranges::reverse(nodes);
    if(it/2==1)rotate(nodes.begin(),nodes.begin()+nodes.size()/3,nodes.end());
    if(it/2==2)rotate(nodes.begin(),nodes.begin()+2*nodes.size()/3,nodes.end());
    if(it/2==3){mt19937 ord(954183+it);shuffle(nodes.begin(),nodes.end(),ord);}
    if(it/2==4){mt19937 ord(754181+it);shuffle(nodes.begin(),nodes.end(),ord);}
    if(!long_branches)p.spurs(nodes,w.saved);
    else {
      int ms=it%3==0?p.n+12:p.n/2+12;
      vector<int> new_anchors;
      auto grow=[&](const vector<int>& order,bool recursive) {
        for(int v:order) if(v!=p.goal){
          vector<int> best;
          for(int u:p.adj[v]) {
            auto trial=w.chain(v,u,it,recursive?ms/2:ms);
            if(trial.size()>best.size())best=move(trial);
          }
          for(int u:best)w.saved[u]=1;
          if(!recursive)for(int j=1;j+1<int(best.size());++j)
            if(j%2==0)new_anchors.push_back(best[j]);
        }
      };
      grow(nodes,false);
      grow(new_anchors,true);
    }
    int val=score(w.saved,0,2);
    if(val<0)break;
    ++tested;
    selection.emplace_back(val,move(w.saved));
  }
  auto win=base;
  int best=-1;
  // Fresh common priority tapes for confirmation, with the original in race.
  stable_sort(selection.begin()+1,selection.end(),[](const auto& l,const auto& r){return l.first>r.first;});
  for(int j=0;j<int(selection.size())&&j<4;++j) {
    int val=score(selection[j].second,2,5);
    if(val<0)break;
    val+=selection[j].first;
    if(val>best){best=val;win=selection[j].second;}
  }
  return win;
}
static int act(Clock::time_point begin) {
  ios::sync_with_stdio(false);cin.tie(nullptr);
  Problem p;p.read();
  // Common frozen prior: exactly the same deterministic 30 starts as before.
  auto spine=flat_trail(p,begin+chrono::milliseconds(300));
  vector<char> base(p.n*p.n);
  for(int v:spine)base[v]=1;
  if(AHC054_MODE!=3&&AHC054_MODE!=4)p.spurs(spine,base);
  const auto deadline=begin+chrono::milliseconds(AHC054_MS);
  const bool uniform=AHC054_MODE==1||AHC054_MODE==4;
  const bool policy=AHC054_MODE>=1&&AHC054_MODE<=4;
  Setter w(p,base);
  Posterior belief(p);
  int steps=0,opened=0,chains=0,trials=0,informative=0,mismatch=0,port=0,simulated=0;
  double sum_prob=0,sum_uniform=0;
  bool frozen=false,previous=false;
  for(;;) {
    int y,x,k;if(!(cin>>y>>x>>k))break;
    const int pos=y*p.n+x;
    for(int i=0;i<k;++i) {
      int a,b;cin>>a>>b;int v=a*p.n+b;
      const char type=p.empty[v]&&!w.plant[v]?1:2;
      if(policy&&previous&&!frozen)mismatch+=w.know[v]!=type;
      w.know[v]=type;
    }
    if(pos==p.goal)break;
    if(frozen){cout<<"-1\n"<<flush;break;}
    if(policy&&previous){belief.observe(pos);++informative;}
    if(AHC054_MODE==5||AHC054_MODE==6)
      w.saved=static_portfolio(p,spine,move(base),deadline,port,simulated,AHC054_MODE==5);
    if(AHC054_MODE==5||AHC054_MODE==6||Clock::now()>=deadline||w.know[p.goal]==1) {
      auto blockers=w.freeze();for(int v:blockers)w.plant[v]=1;
      output_action(p,blockers);frozen=true;
      ++steps;continue;
    }
    if(policy) {
      vector<int> best;
      double quality=1.50,bp=0,bu=0;
      for(int root:p.adj[pos]) if(w.valid(root)) {
        vector<int> branch;
        for(int style=1;style<=3;++style) {
          auto a=w.chain(pos,root,style,min(45,p.n+10));
          if(a.size()>branch.size())branch=move(a);
        }
        if(branch.empty())continue;
        ++trials;
        for(int u:branch)w.saved[u]=1;
        w.temp_know=w.know;w.trial.clear();w.rays(pos,w.temp_know,w.trial);
        auto probs=belief.conditioned(w.temp_know,pos,p.goal,root,uniform,false);
        for(int u:branch)w.saved[u]=0;
        const double utility=probs[0]*branch.size();
        if(probs[0]>=0.16&&utility>quality){best=move(branch);quality=utility;bp=probs[0];bu=probs[1];}
      }
      if(!best.empty()) {
        ++chains;opened+=best.size();sum_prob+=bp;sum_uniform+=bu;
        for(int u:best)w.saved[u]=1;
      }
    }
    w.temp_know=w.know;
    w.trial.clear();w.rays(pos,w.temp_know,w.trial);
    if(policy)belief.conditioned(w.temp_know,pos,p.goal,-1,false,true);
    w.know.swap(w.temp_know);
    for(int u:w.trial)w.plant[u]=1;
    output_action(p,w.trial);
    ++steps;previous=true;
  }
  if(AHC054_TRACE) {
    const double ms=chrono::duration<double,milli>(Clock::now()-begin).count();
    cerr<<"S "<<spine.size()-1<<' '<<steps<<' '<<opened<<' '<<chains<<' '<<trials<<' '
        <<informative<<' '<<belief.zero<<' '<<mismatch<<' '<<sum_prob<<' '<<sum_uniform<<' '
        <<port<<' '<<simulated<<' '<<ms<<'\n';
  }
  return 0;
}
