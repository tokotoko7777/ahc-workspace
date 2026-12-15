#ifndef AHC054_SWITCH
#define AHC054_SWITCH 1
#endif
#ifndef AHC054_PLAN_MS
#define AHC054_PLAN_MS 760
#endif
#ifndef AHC054_ACTIVE_MS
#define AHC054_ACTIVE_MS 1310
#endif
#ifndef AHC054_REFIT
#define AHC054_REFIT 7
#endif
#ifndef AHC054_CONFIDENCE
#define AHC054_CONFIDENCE 1
#endif
namespace online54 {
struct Visibility {vector<char> revealed;vector<int> blockers;};
struct Metrics{int proposals=0,decisions=0,switches=0,scenarios=0,compatible_sum=0,turns=0,cutoff=0,posterior_resets=0;};
static Visibility inspect(const Problem& p,const vector<char>& saved,const vector<char>& old,int pos) {
  Visibility ans{old,{}};
  const int y0=pos/p.n,x0=pos%p.n;
  constexpr int dy[]={-1,1,0,0},dx[]={0,0,-1,1};
  for(int d=0;d<4;++d)for(int y=y0+dy[d],x=x0+dx[d];0<=y&&y<p.n&&0<=x&&x<p.n;y+=dy[d],x+=dx[d]){
    const int u=y*p.n+x;
    if(saved[u]){assert(old[u]!=2);ans.revealed[u]=1;continue;}
    assert(old[u]!=1);
    if(!old[u]&&p.empty[u])ans.blockers.push_back(u);
    ans.revealed[u]=2;break;
  }
  return ans;
}
static int act(Clock::time_point begin) {
  ios::sync_with_stdio(false);cin.tie(nullptr);
  Problem p;p.read();
  const auto spine=flat_trail(p,begin+chrono::milliseconds(280));
  vector<char> base(p.n*p.n);
  for(int v:spine)base[v]=1;
  p.spurs(spine,base);
  fold54::Report meta;
  const auto plan_end=begin+chrono::milliseconds(AHC054_PLAN_MS);
  const auto active_end=begin+chrono::milliseconds(AHC054_ACTIVE_MS);
  vector<vector<char>> bank;
  const auto static_board=fold54::choose(p,spine,base,plan_end,meta,&bank);
  if(bank.empty())bank.push_back(static_board);
  assert(bank.front()==static_board);
  vector<int> alive(bank.size());iota(alive.begin(),alive.end(),0);
  Fictional sim(p);
  Posterior posterior(p);
  Metrics met;
  mt19937 rng(54694623);
  vector<char> old(p.n*p.n);old[p.start]=1;
  vector<int> last_blocked;
  bool have_previous=false,all_planted=false;
  int picked=0;
  auto finish=[&](int k){
    vector<int> walls;
    for(int u=0;u<p.n*p.n;++u)if(p.empty[u]&&old[u]==0&&!bank[k][u])walls.push_back(u);
    output_action(p,walls);
    all_planted=true;
  };
  for(;;){
    int y,x,info;
    if(!(cin>>y>>x>>info))break;
    const int pos=y*p.n+x;
    for(int i=0;i<info;++i){
      int u,v;cin>>u>>v;const int j=u*p.n+v;
      if(!all_planted)assert(old[j]||!have_previous);
    }
    if(pos==p.goal)break;
    if(all_planted){cout<<"-1\n"<<flush;break;}
    if(AHC054_SWITCH==0||alive.size()==1||Clock::now()>=active_end||old[p.goal]==1){
      met.cutoff+=Clock::now()>=active_end;finish(picked);++met.turns;continue;
    }
    if(have_previous)posterior.observe(pos);
    vector<Visibility> visibility;
    for(int k:alive)visibility.push_back(inspect(p,bank[k],old,pos));
    int choice=int(find(alive.begin(),alive.end(),picked)-alive.begin());
    assert(choice<int(alive.size()));
    const auto prev=choice;
    vector<int> rivals;
    for(int i=0;i<int(alive.size());++i)
      if(visibility[i].revealed!=visibility[choice].revealed)rivals.push_back(i);
    if(!rivals.empty()&&met.turns>0){
      ++met.decisions;met.proposals+=int(rivals.size());
      const int k=AHC054_REFIT;
      vector<double> cdf(p.n*p.n);
      partial_sum(posterior.mass.begin(),posterior.mass.end(),cdf.begin());
      vector<int> target(k,-1);
      double offset=generate_canonical<double,30>(rng);
      for(int j=0;j<k;++j)if(cdf.back()>1e-12){
        const double q=(j+offset)*cdf.back()/k;
        auto it=upper_bound(cdf.begin(),cdf.end(),q);
        if(it!=cdf.end())target[j]=int(it-cdf.begin());
      }
      shuffle(target.begin(),target.end(),rng);
      vector<vector<int>> tapes(k,vector<int>(p.n*p.n));
      for(auto& tape:tapes){iota(tape.begin(),tape.end(),0);shuffle(tape.begin(),tape.end(),rng);}
      vector<int> controls;
      auto evaluate=[&](int c,vector<int>& values) {
        values.clear();
        for(int j=0;j<k;++j){
          int v=sim.evaluate(bank[alive[c]],tapes[j],active_end,&old,pos,target[j]);
          if(v<0)return false;
          values.push_back(v);++met.scenarios;
        }
        return true;
      };
      if(evaluate(choice,controls)){
        double best=0.;
        vector<int> res;
        // One unaltered factory plan per comparison, same latent draws/tapes.
        for(int c:rivals){
          if(!evaluate(c,res))break;
          double sum=0,sq=0;
          for(int j=0;j<k;++j){
            const double d=res[j]-controls[j];
            sum+=d;sq+=d*d;
          }
          const double mu=sum/k;
          const double std_mean=sqrt(max(0.,sq/k-mu*mu)/max(1,k-1));
          const double q=mu-(AHC054_CONFIDENCE?0.28*std_mean+2.0:0.0);
          if(q>best){best=q;choice=c;}
        }
      }
    }
    if(choice!=prev)++met.switches;
    picked=alive[choice];
    const auto& vis=visibility[choice];
    posterior.conditioned(vis.revealed,pos,p.goal,-1,false,true);
    vector<int> next;
    for(int i=0;i<int(alive.size());++i)if(visibility[i].revealed==vis.revealed)next.push_back(alive[i]);
    assert(!next.empty());
    old=vis.revealed;
    alive.swap(next);
    output_action(p,vis.blockers);
    ++met.turns;met.compatible_sum+=alive.size();have_previous=true;
  }
  if(AHC054_TRACE) {
    cerr<<"P "<<meta.possible<<' '<<meta.near<<' '<<meta.pairs<<' '<<meta.trials<<' '<<meta.simulations<<' '
        <<meta.selected<<' '<<meta.length<<' '<<meta.detour<<'\n';
    cerr<<"V "<<bank.size()<<' '<<met.proposals<<' '<<met.decisions<<' '<<met.switches<<' '
        <<met.scenarios<<' '<<met.compatible_sum<<' '<<met.turns<<' '<<met.cutoff<<' '<<posterior.zero<<'\n';
  }
  return 0;
}
}
