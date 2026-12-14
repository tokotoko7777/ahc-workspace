struct Mask100 {
  uint64_t x=0,y=0;
  void add(int i){(i<64?x:y)|=uint64_t(1)<<(i%64);}
  void erase(int i){(i<64?x:y)&=~(uint64_t(1)<<(i%64));}
  bool at(int i) const {return ((i<64?x:y)>>(i%64))&1;}
  bool empty() const {return (x|y)==0;}
  int count() const {return popcount(x)+popcount(y);}
  Mask100 operator|(Mask100 z) const {return {x|z.x,y|z.y};}
  Mask100 operator&(Mask100 z) const {return {x&z.x,y&z.y};}
  bool subset(Mask100 z) const {return !(x&~z.x)&&!(y&~z.y);}
  template<class F> void each(F f) const {
    for(uint64_t v=x;v;v&=v-1) f(countr_zero(v));
    for(uint64_t v=y;v;v&=v-1) f(64+countr_zero(v));
  }
};
struct WorkStats {
  uint64_t warm_hash=0;
  Int warm=0,warm_mst=0,warm_joint=0;
  Int twig_delta=0,twig_delta_wire=0,twig_delta_power=0;
  int warm_ms=0,single_tries=0,extra_steps=0,single_legal=0,single_best=0;
  int twig_tries=0,twig_pairs=0,twig_legal=0,twig_accepted=0,twig_best=0;
  int both_only=0,frontiers=0,frontier_options=0,twig_cost_queries=0,twig_two_receivers=0;
};
struct Edit {
  Radio& s;
  array<int,MAXN> prev;
  array<int,MAXN> ids;
  int size=0;
  explicit Edit(Radio& s):s(s){prev.fill(-1);}
  void set(int i,int p){
    if(prev[i]<0){prev[i]=s.power[i];ids[size++]=i;}
    s.set(i,p);
  }
  void keep(){size=0;}
  ~Edit(){for(int j=0;j<size;++j)s.set(ids[j],prev[ids[j]]);}
};

struct Donors {int a,b; Int reclaim;};
vector<Donors> twig_roots(const Instance& in,const vector<int>& p,const vector<int>& wire){
  vector<array<int,2>> adj[MAXN];
  for(int e=0;e<in.m;++e)if(wire[e]){
    auto [a,b,w]=in.edges[e];
    adj[a].push_back({b,w}); adj[b].push_back({a,w});
  }
  array<int,MAXN> parent{},edge{};
  parent.fill(-1); parent[0]=0;
  vector<int> order{0};
  for(size_t j=0;j<order.size();++j){
    int v=order[j];
    for(auto [u,w]:adj[v])if(parent[u]<0){
      parent[u]=v; edge[u]=w; order.push_back(u);
    }
  }
  array<Mask100,MAXN> desc{};
  for(int v=1;v<in.n;++v)if(p[v]>0){
    assert(parent[v]>=0);
    desc[v].add(v);
  }
  vector<Donors> out;
  bool used[MAXN][MAXN]{};
  for(int i=int(order.size())-1;i>0;--i){
    int v=order[i];
    auto mask=desc[v];
    if(mask.count()==2){
      int a=-1,b=-1;
      mask.each([&](int j){if(a==-1)a=j;else b=j;});
      if(!used[a][b]){
        used[a][b]=true;out.push_back({a,b,0});
      }
    }
    desc[parent[v]]=desc[parent[v]]|mask;
  }
  for(auto& d:out){
    Mask100 m;m.add(d.a);m.add(d.b);
    for(int v:order) if(v && !desc[v].empty() && desc[v].subset(m)) d.reclaim+=edge[v];
  }
  sort(out.begin(),out.end(),[](const Donors& a,const Donors& b){
    return tuple{-a.reclaim,a.a,a.b}<tuple{-b.reclaim,b.a,b.b};
  });
  return out;
}

// For fixed recipients a,b, each house w requires pa>=ra[w] or pb>=rb[w].
// scan preferred thresholds of a; the remaining maximal radius for b is a suffix max.
template<class A,class B,class F>
void frontier(const vector<int>& ordered,int pa0,int pb0,A ra,B rb,vector<int>& tail,F emit){
  int n=ordered.size();tail.resize(n+1);tail[n]=0;
  for(int i=n-1;i>=0;--i)tail[i]=max(tail[i+1],rb(ordered[i]));
  int pa=pa0,i=0;
  for(;;){
    while(i<n && ra(ordered[i])<=pa)++i;
    int pb=max(pb0,tail[i]);
    if(pb<=5000)emit(pa,pb);
    if(i==n||ra(ordered[i])>5000)break;
    pa=ra(ordered[i]);
  }
}
struct Transfer {
  int a=-1,b=-1,pa=0,pb=0;
  Int radio_delta=INF;
};
struct Workspace {
  const Instance& in;
  vector<Mask100> can;
  vector<int> seen,order,tail;
  int stamp=0;
  array<Transfer,101*101> best;
  vector<int> signatures;
  explicit Workspace(const Instance& in):in(in),can(in.k),seen(in.k){
    for(int j=0;j<in.k;++j)for(int v:in.available[j])can[j].add(v);
    signatures.reserve(in.n*in.n);
    order.reserve(in.k);tail.reserve(in.k+1);
  }
  // Input s has the two donors already switched off. Only radius growth is proposed.
  void replacements(const Radio& s,const vector<int>& lost,Donors d,Clock::time_point stop,WorkStats& stats){
    for(int i:signatures)best[i]=Transfer{};
    signatures.clear();
    auto offer=[&](int a,int b,int pa,int pb){
      auto delta=[&](int v,int r){return v<0?0LL:Int(r)*r-Int(s.power[v])*s.power[v];};
      Int cost=delta(a,pa)+delta(b,pb);
      int x=a>0&&pa>0&&!s.power[a]?a:100;
      int y=b>0&&pb>0&&!s.power[b]?b:100;
      if(x>y)swap(x,y);
      int q=x*101+y;
      if(cost<best[q].radio_delta){
        if(best[q].radio_delta==INF)signatures.push_back(q);
        best[q]={a,b,pa,pb,cost};
      }
    };
    if(lost.empty()){offer(-1,-1,0,0);return;}
    Mask100 bad;bad.add(d.a);bad.add(d.b);
    Mask100 eligible{},common{};
    int anchor=-1,small=101;
    for(int h:lost){
      auto cand=can[h];cand.erase(d.a);cand.erase(d.b);
      int n=cand.count();
      if(!n)return;
      if(anchor==-1)common=cand;else common=common&cand;
      eligible=eligible|cand;
      if(n<small){anchor=h;small=n;}
    }
    common.each([&](int a){
      int pa=s.power[a];
      for(int h:lost)pa=max(pa,in.radius[a][h]);
      offer(a,-1,pa,0);
    });
    auto anchors=can[anchor];anchors.erase(d.a);anchors.erase(d.b);
    anchors.each([&](int a){
      if(Clock::now()>=stop)return;
      auto mates=eligible;mates.erase(a);
      for(int h:lost)if(in.radius[a][h]>5000)mates=mates&can[h];
      order=lost;
      sort(order.begin(),order.end(),[&](int u,int v){return in.radius[a][u]<in.radius[a][v];});
      mates.each([&](int b){
        if((a>b&&anchors.at(b))||Clock::now()>=stop)return;
        ++stats.frontiers;
        frontier(order,s.power[a],s.power[b],
                 [&](int h){return in.radius[a][h];},[&](int h){return in.radius[b][h];},tail,
                 [&](int pa,int pb){++stats.frontier_options;offer(a,b,pa,pb);});
      });
    });
  }
};

struct Proposal {Int total,wire; int receivers;};
vector<int> exact_wire(const Instance& in,const vector<int>& p){
  vector<unsigned char> scratch;
  vector<int> base;
  Int val=in.mst(p,scratch,&base);
  return steiner(in,p,base,val,Clock::time_point::max());
}
Int wire_cost(const Instance& in,const vector<int>& wire){
  Int total=0;
  for(int e=0;e<in.m;++e)if(wire[e])total+=in.edges[e].w;
  return total;
}
Int radio_cost(const vector<int>& p){
  Int total=0;for(int x:p)total+=Int(x)*x;
  return total;
}
uint64_t warm_fingerprint(const vector<int>& p){
  uint64_t h=1469598103934665603ULL;
  for(int x:p)h=(h^uint64_t(x))*1099511628211ULL;
  return h;
}

optional<Proposal> dual(const Instance& in,Radio& s,JointCost& net,Edit& change,
                        Workspace& w,mt19937& rng,Clock::time_point stop,WorkStats& stats){
  ++stats.twig_tries;
  auto wire=exact_wire(in,s.power);
  auto twigs=twig_roots(in,s.power,wire);
  if(twigs.empty()||Clock::now()>=stop)return nullopt;
  ++stats.twig_pairs;
  int prefix=min<int>(8,twigs.size());
  const auto d=twigs[rng()%prefix];
  int pa0=s.power[d.a],pb0=s.power[d.b], ea=s.end[d.a],eb=s.end[d.b];
  change.set(d.a,0);change.set(d.b,0);
  ++w.stamp;
  vector<int> lost;lost.reserve(ea+eb);
  for(int v:{d.a,d.b}){
    const int end=v==d.a?ea:eb;
    for(int i=0;i<end;++i){
      auto [r,h]=in.reaches[v][i];
      if(s.covered[h]||w.seen[h]==w.stamp)continue;
      w.seen[h]=w.stamp;lost.push_back(h);
      stats.both_only+=(in.radius[d.a][h]<=pa0 && in.radius[d.b][h]<=pb0);
    }
  }
  w.replacements(s,lost,d,min(stop,Clock::now()+chrono::milliseconds(3)),stats);
  if(w.signatures.empty()||Clock::now()>=stop)return nullopt;
  ++stats.twig_legal;

  // Actual cable cost is recomputed for shortlisted activation bitmasks.
  vector<int> tmp=s.power;
  vector<unsigned char> scratch;
  vector<pair<Int,int>> ranked;ranked.reserve(w.signatures.size());
  auto set_tmp=[&](const Transfer& x){
    if(x.a>=0)tmp[x.a]=x.pa;
    if(x.b>=0)tmp[x.b]=x.pb;
  };
  auto undo_tmp=[&](const Transfer& x){
    if(x.a>=0)tmp[x.a]=s.power[x.a];
    if(x.b>=0)tmp[x.b]=s.power[x.b];
  };
  int cheap=w.signatures[0];
  for(int key:w.signatures){
    const auto& x=w.best[key];
    if(x.radio_delta<w.best[cheap].radio_delta)cheap=key;
    set_tmp(x);
    ranked.push_back({x.radio_delta+in.mst(tmp,scratch),key});
    undo_tmp(x);
  }
  const int cap=min<int>(7,ranked.size());
  partial_sort(ranked.begin(),ranked.begin()+cap,ranked.end());
  bool tested_cheap=false;
  int selected=-1;
  Int value=INF,cable=0;
  for(int i=0;i<=cap&&Clock::now()<stop;++i){
    const int key=i<cap?ranked[i].second:cheap;
    if(i==cap&&tested_cheap)continue;
    tested_cheap|=(key==cheap);
    const auto& x=w.best[key];
    set_tmp(x);
    const Int c=net(tmp);
    ++stats.twig_cost_queries;
    const Int total=x.radio_delta+s.cost+c;
    undo_tmp(x);
    if(total<value){value=total;cable=c;selected=key;}
  }
  if(selected<0)return nullopt;
  const auto& x=w.best[selected];
  int n=0;
  if(x.a>=0&&x.pa>s.power[x.a]){change.set(x.a,x.pa);++n;}
  if(x.b>=0&&x.pb>s.power[x.b]){change.set(x.b,x.pb);++n;}
  for(int j:lost)assert(s.covered[j]>0);
  assert(s.cost+cable==value);
  stats.twig_two_receivers+=(n==2);
  return Proposal{value,cable,n};
}

optional<Proposal> single(const Instance& in,Radio& s,JointCost& net,Edit& change,
                          vector<int>& lost,mt19937& rng,WorkStats& stats){
  ++stats.single_tries;
  const int v=rng()%in.n, old=s.power[v],oldend=s.end[v];
  if(!oldend)return nullopt;
  int i;
  const unsigned u=rng()%10;
  if(u<2)i=0;
  else if(u<5)i=rng()%oldend;
  else i=max(0,oldend-1-int(rng()%min(12,oldend)));
  const int p=min(old-1,i>0?in.reaches[v][i-1].first:0);
  change.set(v,p);
  lost.clear();
  for(int at=s.end[v];at<oldend;++at){
    int j=in.reaches[v][at].second;
    if(!s.covered[j])lost.push_back(j);
  }
  shuffle(lost.begin(),lost.end(),rng);
  for(int h:lost)if(!s.covered[h]){
    Int most=INF;int pick=-1;
    for(int a:in.available[h])if(a!=v){
      const int r=in.radius[a][h],old=s.power[a];
      Int delta=Int(r)*r-Int(old)*old+(old==0&&a!=0?in.activation[a]/2:0);
      if(delta<most)most=delta,pick=a;
    }
    if(pick<0)return nullopt;
    change.set(pick,in.radius[pick][h]);
  }
  ++stats.single_legal;
  const Int c=net(s.power);
  return Proposal{s.cost+c,c,0};
}

template<int Arm>
vector<int> extend(const Instance& in,const vector<int>& initial,JointCost& net,
                   Clock::time_point stop,WorkStats& stats){
  const auto start=Clock::now();
  if(start>=stop)return initial;
  vector<int> answer=initial,lost;
  lost.reserve(in.k);
  Radio s(in);
  for(int j=0;j<in.n;++j)s.set(j,initial[j]);
  const auto width=chrono::duration<double>(stop-start).count();
  Int wire=net(s.power),current=s.cost+wire,best=current;
  mt19937 rng(247662490);
  Workspace w(in);
  double temp=750000;
  for(int iter=0;;++iter){
    const auto t=Clock::now();
    if(t>=stop)break;
    if((iter&31)==0){
      double pos=chrono::duration<double>(t-start).count()/width;
      temp=750000.*pow(0.0015,pos);
    }
    ++stats.extra_steps;
    auto use=[&](const Proposal& q,Edit& change,bool twig){
      if(q.total>current&&generate_canonical<double,32>(rng)>=exp((current-q.total)/temp))return;
      if(twig){
        ++stats.twig_accepted;
        stats.twig_delta+=q.total-current;
        stats.twig_delta_wire+=q.wire-wire;
        stats.twig_delta_power+=(q.total-q.wire)-(current-wire);
      }
      current=q.total;wire=q.wire;
      change.keep();
      if(current<best){
        best=current;answer=s.power;
        if(twig)++stats.twig_best;else ++stats.single_best;
      }
    };
    if constexpr(Arm==2) if((iter&31)==0){
      Edit tx(s);
      if(auto q=dual(in,s,net,tx,w,rng,stop,stats)){
        use(*q,tx,true);
        continue;
      }
    }
    Edit tx(s);
    if(auto q=single(in,s,net,tx,lost,rng,stats))use(*q,tx,false);
  }
  return answer;
}
