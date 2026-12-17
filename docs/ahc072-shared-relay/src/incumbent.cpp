#pragma GCC optimize("O3")
#include <bits/stdc++.h>
using namespace std;
#ifndef MIX_KIND
#define MIX_KIND 4
#endif
#ifndef MIX_FAST
#define MIX_FAST 1
#endif
#ifndef MIX_FRESH_CONTROL
#define MIX_FRESH_CONTROL 0
#endif
#ifndef POST_CAP
#define POST_CAP 8
#endif
#ifndef POST_MODE
#define POST_MODE 3
#endif
#ifndef POST_SHARE
#define POST_SHARE 40
#endif
#ifndef POST_NEUTRAL
#define POST_NEUTRAL 1
#endif
#ifndef MODE
#define MODE 7
#endif
#ifndef BUDGET_MS
#define BUDGET_MS 1450
#endif
#ifndef LIVE_M
#define LIVE_M 7
#endif
#ifndef EXACT_M
#define EXACT_M 11
#endif
#ifndef FIXED_TRIALS
#define FIXED_TRIALS 0
#endif
#ifndef WINDOW_CACHE
#define WINDOW_CACHE 1
#endif
#ifndef STAGE_MIX
#define STAGE_MIX 1
#endif
#ifndef TREE_MODE
#define TREE_MODE 0
#endif
#ifndef SINGLE_BRIDGE
#define SINGLE_BRIDGE 0
#endif
#ifndef BRANCH_PATCH
#define BRANCH_PATCH 0
#endif
#ifndef PATCH_FRONT_PCT
#define PATCH_FRONT_PCT 54
#endif
#ifndef PATCH_NEUTRAL
#define PATCH_NEUTRAL 2
#endif
#ifndef PATCH_SPEED
#define PATCH_SPEED 15
#endif
#ifndef PATCH_MODE
#define PATCH_MODE 1
#endif
#ifndef CONSTRUCT
#define CONSTRUCT 4
#endif
#ifndef CARGO_BEAM
#define CARGO_BEAM 0
#endif
#ifndef SCHEDULE_MODE
#define SCHEDULE_MODE 0
#endif
#ifndef FRONT_REPEAT
#define FRONT_REPEAT 0
#endif
namespace {
using Clock=chrono::steady_clock;
constexpr int V=400, UN=30000, CAP=7;
constexpr char dirs[]="UDLR";
using Ray=array<array<short,2>,4>;
using Sheet=array<short,V>;
struct Move{short p;uint8_t k,d,z;};
struct Reach{
  Sheet dist,pre;
  array<uint8_t,V> dir,len;
};
struct Stats{
  int phase_start=0,post_trials=0,post_keep=0,post_gain=0,post_fail=0;
  int cache_hit=0,cache_write=0,cache_visits=0,order_tries=0,order_done=0;
  int greedy=0,blocks=0,trials=0,metric=0,partition=0,strict=0,split=0,exact=0,optimistic=0,certified=0,win_g=0,win_p=0;
  int part_trials=0,part_accept=0,exact_mix=0,exact_mix_keep=0;
  int tree_trials=0,tree_relaxed=0,tree_legal=0,tree_gain=0;
  int single_trials=0,single_accept=0,single_saved=0;
  int join_nodes=0,join_shared=0,join_gain=0;
  int forest_solved=0,forest_best=100000,forest_prefix=0,forest_left=0;
  int cargo_trials=0,cargo_kept=0,cargo_states=0,cargo_gain=0;
  int bfs_hit=0,bfs_miss=0,stage_trials=0,stage_accept=0,stage_gain=0,stage_completions=0;
  int schedule_trials=0,schedule_rebuild=0,schedule_accept=0,schedule_gain=0,schedule_routegain=0,schedule_maxspan=0;
  int patch_attempts=0,patch_gains=0,patch_accept=0,patch_states=0,patch_rstates=0,patch_reverse=0,patch_alt_exit=0,patch_duplicate=0,patch_neutral=0;
  int mix_windows=0,mix_trials=0,mix_complete=0,mix_accept=0,mix_split=0,mix_gain=0;
  int fixed_margin=0,full_local_gain=0,max_group=0,separate=0,realized_rides=0,live_exact=0;
};
struct Problem{
  int n,K,s;
  array<Ray,V> ray;
  Sheet g0,homes;
  array<Sheet,12> d0;
  int people=0;
  void read(){
    cin>>n>>K;s=n*n;assert(s<=V);
    vector<string> f(n);for(auto& z:f)cin>>z;
    g0.fill(-1);homes.fill(-1);
    constexpr int dy[]={-1,1,0,0},dx[]={0,0,-1,1};
    for(int p=0;p<s;++p){
      char c=f[p/n][p%n];
      if('a'<=c&&c<'a'+K){g0[p]=c-'a';++people;}
      if('A'<=c&&c<'A'+K)homes[c-'A']=p;
      for(int d=0;d<4;++d){
        ray[p][d].fill(-1);
        if(c=='#')continue;
        for(int z=1;z<=2;++z){
          int y=p/n+z*dy[d],x=p%n+z*dx[d];
          if(y<0||y>=n||x<0||x>=n||f[y][x]=='#')break;
          ray[p][d][z-1]=y*n+x;
        }
      }
    }
    for(int c=0;c<K;++c)d0[c]=search(homes[c],homes[c],g0,false).dist;
  }
  Reach search(int source,int home,const Sheet& ground,bool use_support=true,int until=-1,bool avoid_ground=false)const{
    Reach r;
    r.dist.fill(-1);r.dist[source]=0;
    short q[V];q[0]=source;int end=1;
    for(int i=0;i<end;++i){
      int p=q[i];if(p==home&&p!=source)continue;
      int stride=1+int(!avoid_ground&&use_support&&p!=source&&ground[p]>=0);
      for(int d=0;d<4;++d){
        for(int z=0;z<stride;++z){
          int u=ray[p][d][z];if(u<0||r.dist[u]>=0||(avoid_ground&&ground[u]>=0))continue;
          r.dist[u]=r.dist[p]+1;r.pre[u]=p;r.dir[u]=d;r.len[u]=z+1;
          if(u==until)return r;
          q[end++]=u;
        }
      }
    }
    return r;
  }
  void follow(vector<Move>& out,int a,int b,const Reach& r,const Sheet& ground)const{
    assert(r.dist[b]>=0);
    int old=out.size();
    out.resize(old+r.dist[b]);
    for(int p=b,j=int(out.size())-1;p!=a;p=r.pre[p],--j){
      int u=r.pre[p];out[j]={(short)u,(uint8_t)(ground[u]>=0),r.dir[p],r.len[p]};
    }
  }
  int first(const Sheet& g,mt19937& rng,int randomized,int color=-1)const{
    int ans=-1,best=-1;
    for(int p=0;p<s;++p)if(g[p]>=0&&(color<0||color==g[p])){
      int key=32*d0[g[p]][p]+(randomized?int(rng()%640):0);
      if(key>best)ans=p,best=key;
    }
    return ans;
  }
  void greedy_caravan(int at,Sheet& g,vector<Move>& out,int max_carry=CAP)const{
    int c=g[at],h=homes[c],count=1;
    g[at]=-1;
    for(;;){
      auto r=search(at,h,g);
      assert(r.dist[h]>0);
      int which=-1,rank=INT_MIN;
      if(count<max_carry)for(int p=0;p<s;++p)if(g[p]==c&&0<=r.dist[p]&&r.dist[p]<r.dist[h]){
        int score=12*(r.dist[h]-r.dist[p])-3*d0[c][p];
        if(score>rank){rank=score;which=p;}
      }
      if(which<0){follow(out,at,h,r,g);return;}
      follow(out,at,which,r,g);g[which]=-1;at=which;++count;
    }
  }
  vector<Move> greedy_itinerary(Clock::time_point end,int seed=0,int max_carry=CAP)const{
    auto g=g0;vector<Move> out;
    mt19937 rng(720171+max(0,seed-1));
    for(int p;(p=first(g,rng,seed))>=0;){
      if(seed&&Clock::now()>=end)return {};
      greedy_caravan(p,g,out,max_carry);
    }
    return out;
  }

  using Route=vector<int>;
  struct Dist {
    int m,h;
    vector<int> point;
    vector<vector<int>> d;
    vector<int> home;
  };
  Dist metric(const Sheet& initial,int c,vector<int> points,bool erase_self)const{
    const int m=points.size(),h=homes[c];
    Dist t{m,h,move(points),vector<vector<int>>(m,vector<int>(m,UN)),vector<int>(m)};
    Sheet fixed=initial;
    if(erase_self)for(int p:t.point)fixed[p]=-1;
    for(int i=0;i<m;++i){
      const auto r=search(t.point[i],h,fixed);
      t.home[i]=r.dist[h];assert(t.home[i]!=-1);
      for(int j=0;j<m;++j)if(r.dist[t.point[j]]>=0)t.d[i][j]=r.dist[t.point[j]];
    }
    return t;
  }
  static vector<Route> partition_exact(const Dist& t,int cap){
    const int m=t.m,q=1<<m;
    vector<int> dp(q*m,UN),cost(q,UN),best(q,UN),last(q,-1),group(q);
    vector<int8_t> pre(q*m,-1);
    for(int j=0;j<m;++j)dp[(1<<j)*m+j]=0;
    for(int mask=1;mask<q;++mask){
      const int pr=popcount(unsigned(mask));
      if(pr>cap)continue;
      for(unsigned a=mask;a;a&=a-1){
        const int j=countr_zero(a),v=dp[mask*m+j];
        if(v>=UN)continue;
        if(v+t.home[j]<cost[mask])cost[mask]=v+t.home[j],last[mask]=j;
        if(pr==cap)continue;
        for(unsigned b=(q-1)^mask;b;b&=b-1){
          int k=countr_zero(b);
          int u=v+t.d[j][k];
          int idx=(mask|(1<<k))*m+k;
          if(u<dp[idx])dp[idx]=u,pre[idx]=j;
        }
      }
    }
    best[0]=0;
    for(int mask=1;mask<q;++mask){
      int anchor=mask&-mask,rest=mask^anchor;
      for(int sub=rest;;sub=(sub-1)&rest){
        int piece=sub|anchor;
        int v=cost[piece]+best[mask^piece];
        if(v<best[mask])best[mask]=v,group[mask]=piece;
        if(!sub)break;
      }
    }
    vector<Route> out;
    for(int mask=q-1;mask;mask^=group[mask]){
      Route path;
      int left=group[mask],at=last[left];
      assert(at>=0);
      while(left){
        path.push_back(at);int nxt=pre[left*m+at];left^=1<<at;at=nxt;
      }
      reverse(path.begin(),path.end());
      out.push_back(move(path));
    }
    return out;
  }
  pair<vector<Route>,int> physical_partition(const Sheet& initial,int c,const vector<int>& place,
                                               Clock::time_point end)const{
    const int m=place.size(),h=homes[c],states=1<<m,depth=min(CAP,m),stride=(depth+1)*m;
    constexpr int INF=100000;
    vector<int> dp(states*stride,INF),finished(states,INF),last_home(states,-1);
    vector<int8_t> prev(states*stride,-1);
    finished[0]=0;
    for(int mask=0;mask<states;++mask){
      if((mask&15)==0&&Clock::now()>=end)return {{},-1};
      const int left=(states-1)^mask;
      if(mask){
        Sheet snapshot=initial;
        for(unsigned a=mask;a;a&=a-1)snapshot[place[countr_zero(a)]]=-1;
        for(unsigned a=mask;a;a&=a-1){
          int last=countr_zero(a);
          const auto r=search(place[last],h,snapshot);
          const int home=r.dist[h];assert(home>=1);
          for(int k=1;k<=depth;++k){
            const int cost=dp[mask*stride+k*m+last];
            if(cost>=INF)continue;
            if(cost+home<finished[mask]){
              finished[mask]=cost+home;last_home[mask]=k*m+last;
            }
            if(k>=depth)continue;
            for(unsigned b=left;b;b&=b-1){
              int v=countr_zero(b),d=r.dist[place[v]];
              if(d<0)continue;
              const int idx=(mask|(1<<v))*stride+(k+1)*m+v;
              if(cost+d<dp[idx])dp[idx]=cost+d,prev[idx]=last;
            }
          }
        }
      }
      for(unsigned b=left;b;b&=b-1){
        int v=countr_zero(b),idx=(mask|(1<<v))*stride+m+v;
        if(finished[mask]<dp[idx])dp[idx]=finished[mask],prev[idx]=-1;
      }
    }
    vector<Route> path;
    for(int mask=states-1;mask;){
      Route route;
      const int tag=last_home[mask];assert(tag>=0);
      int k=tag/m,last=tag%m;
      while(k){
        route.push_back(last);
        int from=prev[mask*stride+k*m+last];
        mask^=1<<last;last=from;--k;
      }
      assert(last==-1);
      reverse(route.begin(),route.end());
      path.push_back(move(route));
    }
    reverse(path.begin(),path.end());
    return {move(path),finished.back()};
  }


  static vector<Route> partition_savings(const Dist& t,mt19937& rng,int cap,int noise){
    const int m=t.m;
    vector<Route> paths(m);
    vector<int> group(m),endpoints(m);
    for(int i=0;i<m;++i)paths[i]={i},group[i]=i;
    using Edge=array<int,3>;
    vector<Edge> edges;
    for(int i=0;i<m;++i)for(int j=0;j<m;++j)if(i!=j&&t.d[i][j]<UN){
      int gain=t.home[i]-t.d[i][j];
      if(gain<=0)continue;
      int w=gain*32+(noise?int(rng()%noise):0);
      edges.push_back({w,i,j});
    }
    sort(edges.begin(),edges.end(),greater<Edge>());
    for(auto [w,i,j]:edges){
      int a=group[i],b=group[j];
      if(a==b||paths[a].back()!=i||paths[b].front()!=j||paths[a].size()+paths[b].size()>size_t(cap))continue;
      for(int p:paths[b])paths[a].push_back(p),group[p]=a;
      paths[b].clear();
    }
    vector<Route> ans;
    for(auto& p:paths)if(!p.empty())ans.push_back(move(p));
    return ans;
  }
  static int planned_cost(const Dist& t,const vector<Route>& routes){
    int total=0;
    for(auto& r:routes){
      for(size_t i=1;i<r.size();++i)total+=t.d[r[i-1]][r[i]];
      total+=t.home[r.back()];
    }
    return total;
  }
  vector<Move> execute(const Sheet& initial,int c,const Dist& t,vector<Route> routes,Stats& st,bool certified,int order,mt19937& rng)const{
    const int h=homes[c];
    if(order<2)stable_sort(routes.begin(),routes.end(),[&](const Route& a,const Route& b){
      return pair{d0[c][t.point[a.front()]],a.size()}>pair{d0[c][t.point[b.front()]],b.size()};
    });
    if(order==2)shuffle(routes.begin(),routes.end(),rng);
    auto ground=initial;vector<Move> out;
    for(auto& r:routes){
      int at=-1,count=0;
      st.max_group=max(st.max_group,int(r.size()));
      for(int i:r){
        int v=t.point[i];assert(ground[v]==c);
        if(at>=0){
          auto path=search(at,h,ground,true,v);
          if(path.dist[v]>=0){follow(out,at,v,path,ground);++count;}
          else {
            assert(!certified);++st.split;
            if(path.dist[h]<0)path=search(at,h,ground,true,h);
            follow(out,at,h,path,ground);count=1;
          }
        }else count=1;
        assert(count<=CAP);at=v;ground[v]=-1;
      }
      assert(at>=0);
      auto finish=search(at,h,ground,true,h);
      follow(out,at,h,finish,ground);
    }
    assert(!certified||int(out.size())<=planned_cost(t,routes));
    return out;
  }
  vector<Move> color_greedy(const Sheet& init,int c,mt19937& rng,int order)const{
    auto copy=init;vector<Move> out;
    for(int p;(p=first(copy,rng,order,c))>=0;)greedy_caravan(p,copy,out);
    return out;
  }
  vector<Move> color_plan(const Sheet& g,int c,mt19937& rng,int trial,int mode,Stats& st,Clock::time_point end)const{
    vector<int> points;
    for(int i=0;i<s;++i)if(g[i]==c)points.push_back(i);
    auto base=color_greedy(g,c,rng,trial%3==2);
    if(points.size()<=1)return base;
    int cap=trial%9==8?6:CAP;
    ++st.blocks;
    if(mode>=6&&int(points.size())<=LIVE_M){
      auto [routes,total]=physical_partition(g,c,points,end);
      if(total<0)return base;
      Dist t{int(points.size()),homes[c],points,{},{}};
      auto cand=execute(g,c,t,move(routes),st,false,3,rng);
      ++st.live_exact;
      assert(int(cand.size())==total && cand.size()<=base.size());
      if(cand.size()<base.size()){
        ++st.strict;st.full_local_gain+=base.size()-cand.size();return cand;
      }
      return base;
    }
    const bool stable=mode==3||mode==4||mode>=6||(mode==5&&trial%2==0);
    const auto t=metric(g,c,points,stable);++st.metric;
    bool exact=int(points.size())<=EXACT_M&&(mode!=4);
    if(exact)++st.exact;
    auto groups=exact?partition_exact(t,cap):partition_savings(t,rng,cap,trial%4==0?0:56);
    const int predict=planned_cost(t,groups);
    auto cand=execute(g,c,t,move(groups),st,stable,trial%3,rng);
    st.fixed_margin+=int(cand.size())-predict;
    if(stable)++st.certified;else ++st.optimistic;
    ++st.partition;
    if(cand.size()<base.size()){
      ++st.strict;st.full_local_gain+=base.size()-cand.size();
      return cand;
    }
    return base;
  }
  vector<Move> block_itinerary(Clock::time_point end,int trial,int mode,Stats& st)const{
    auto g=g0;vector<Move> out;
    mt19937 rng(928531+trial);
    for(int p;(p=first(g,rng,trial!=0))>=0;){
      if(Clock::now()>=end)return {};
      int c=g[p];vector<Move> more;
      if(mode==1)more=color_greedy(g,c,rng,trial%3==2);
      else more=color_plan(g,c,rng,trial,mode,st,end);
      out.insert(out.end(),more.begin(),more.end());
      for(int j=0;j<s;++j)if(g[j]==c)g[j]=-1;
    }
    return out;
  }
  using RoutesArena=vector<vector<Move>>;
  struct Ledger {
    const Problem& p;
    Clock::time_point deadline;
    Stats& stats;
    int method,all;
    vector<vector<Move>> route;
    vector<int> lower;
    Ledger(const Problem& q,Clock::time_point end,Stats& st,int mode)
      :p(q),deadline(end),stats(st),method(mode),all((1<<q.K)-1),
        route((all+1)*q.K),lower(all+1,0){}
    Sheet ground(int done)const{
      Sheet g=p.g0;
      for(int i=0;i<p.s;++i)if(g[i]>=0&&(done>>g[i]&1))g[i]=-1;
      return g;
    }
    const vector<Move>* arc(int done,int c,const Sheet& g0){
      const int id=done*p.K+c;
      auto& cost=route[id];
      if(!cost.empty()){++stats.cache_hit;return &cost;}
      if(Clock::now()>=deadline)return nullptr;
      ++stats.cache_write;
      mt19937 rng(1257253+137*id);
      const int live=method==9?6:5;
      cost=p.color_plan(g0,c,rng,(id%6),live,stats,deadline);
      if(method!=7&&Clock::now()<deadline){
        // Both use the identical end-of-block board. Either route may
        // be used without invalidating previously cached outgoing arcs.
        const int variant=method==9?3:(id%2?2:3);
        auto other=p.color_plan(g0,c,rng,(id+3)%6,variant,stats,deadline);
        if(other.size()<cost.size())cost=move(other);
      }
      assert(!cost.empty());
      return &cost;
    }
    vector<Move> materialize(const vector<int>& path)const{
      vector<Move> out;int done=0;
      for(int c:path){
        auto& a=route[done*p.K+c];assert(!a.empty());
        out.insert(out.end(),a.begin(),a.end());done|=1<<c;
      }
      assert(done==all);return out;
    }
    void estimate(){
      array<int,12> single{};
      for(int c=0;c<p.K;++c){
        const auto* a=arc(0,c,p.g0);
        single[c]=a?(int)a->size():0;
      }
      for(int mask=1;mask<=all;++mask){
        int b=countr_zero(unsigned(mask));
        lower[mask]=lower[mask^(1<<b)]+single[b];
      }
    }
    optional<pair<int,vector<int>>> random_walk(mt19937& rng,bool greedy){
      int done=0,cost=0;vector<int> path;
      while(done!=all){
        if(Clock::now()>=deadline)return nullopt;
        auto g=ground(done);
        int c=-1;
        if(greedy){
          int value=INT_MAX;
          for(unsigned xs=all^done;xs;xs&=xs-1){
            int y=countr_zero(xs);
            auto arc0=arc(done,y,g);
            if(!arc0)return nullopt;
            const int delta=int(arc0->size())-(lower[1<<y]?lower[1<<y]:int(arc0->size()));
            const int v=delta*24+int(rng()%37);
            if(v<value){value=v;c=y;}
          }
        }else{
          int m=p.first(g,rng,1);
          assert(m>=0);
          c=g[m];
        }
        auto leg=arc(done,c,g);
        if(!leg)return nullopt;
        cost+=leg->size();path.push_back(c);done|=1<<c;
      }
      return pair{cost,path};
    }
    optional<pair<int,vector<int>>> beam_order(int width,int bias,int incumbent){
      constexpr int INF=100000;
      vector<int> cost(all+1,INF),prev(all+1,-1),f{0};
      cost[0]=0;
      for(int k=0;k<p.K;++k){
        vector<int> next;
        for(int done:f){
          if(Clock::now()>=deadline)return nullopt;
          auto g=ground(done);
          for(unsigned xs=all^done;xs;xs&=xs-1){
            int c=countr_zero(xs),to=done|(1<<c);
            auto a=arc(done,c,g);
            if(!a)return nullopt;
            const int cand=cost[done]+a->size();
            if(cand>=incumbent)continue; // Nonnegative remaining cost; safe.
            if(cand<cost[to]){
              if(cost[to]==INF)next.push_back(to);
              cost[to]=cand;
              prev[to]=done;
            }
          }
        }
        if(next.empty())return nullopt;
        auto score=[&](int id){
          return pair{cost[id]*1024+lower[all^id]*bias,cost[id]};
        };
        if(int(next.size())>width){
          nth_element(next.begin(),next.begin()+width,next.end(),[&](int a,int b){
            return pair{score(a),a}<pair{score(b),b};
          });
          next.resize(width);
        }
        sort(next.begin(),next.end(),[&](int a,int b){return pair{score(a),a}<pair{score(b),b};});
        f.swap(next);stats.cache_visits+=f.size();
      }
      if(cost[all]>=INF)return nullopt;
      vector<int> path;
      for(int done=all;done;done=prev[done]){
        assert(prev[done]>=0);path.push_back(countr_zero(unsigned(done^prev[done])));
      }
      reverse(path.begin(),path.end());
      return pair{cost[all],path};
    }
  };
  vector<Move> coordinated(Clock::time_point deadline,int mode,Stats& st,vector<Move> best,uint32_t seed=0)const{
    Ledger book(*this,deadline,st,mode);
    mt19937 rng(4242072+seed);
    const auto t0=Clock::now();
    const auto span=deadline-t0;
    for(int i=0;i<3&&Clock::now()<deadline;++i){
      auto p=randomized_front(i,deadline,st);
      if(!p.empty()&&p.size()<best.size())best=move(p);
    }
    if(Clock::now()>=deadline)return best;
    book.estimate();
    int bound=best.size();
    vector<int> chosen;
    auto offer=[&](auto result){
      if(result&&result->first<bound){bound=result->first;chosen=move(result->second);}
    };
    for(int i=0;Clock::now()<deadline;++i){
      if(mode==7||i<2||i%3==1){
        offer(book.random_walk(rng,i%2==0));
      }else{
        static constexpr int sizes[]={3,5,8,13,22,34,55,85};
        int w=sizes[min(int(size(sizes))-1,st.order_tries++)];
        auto p=book.beam_order(w,i%2?1024:1120,bound);
        if(p)++st.order_done;
        offer(move(p));
      }
      if(Clock::now()>t0+span*2/3 && book.stats.cache_write>=K*(1<<(K-1)))break;
    }
    if(!chosen.empty()){auto q=book.materialize(chosen);assert(int(q.size())==bound);return q;}
    return best;
  }
  vector<Move> randomized_front(int t,Clock::time_point end,Stats& st)const{
    auto a=greedy_itinerary(end,t+1);
    if(!a.empty())++st.greedy;
    return a;
  }


  struct Packet {Route nodes;vector<Move> moves;};
  vector<Packet> dissect(const vector<Move>& out)const{
    auto g=g0;
    int at=-1,c=-1,survived=0;
    vector<Packet> a;
    for(const auto m:out){
      if(at<0){
        at=m.p;c=g[at];assert(c>=0&&m.k==0);
        a.emplace_back();
      }else assert(m.p==at);
      if(!m.k&&g[at]>=0){
        assert(g[at]==c);a.back().nodes.push_back(at);g[at]=-1;++survived;
      }
      assert(survived>0&&survived<=POST_CAP);
      a.back().moves.push_back(m);
      at=ray[at][m.d][m.z-1];assert(at>=0);
      if(at==homes[c]){at=-1;c=-1;survived=0;}
    }
    assert(at<0&&none_of(g.begin(),g.begin()+s,[](int x){return x>=0;}));
    return a;
  }
  bool packet_path(const Route& nodes,Sheet& g,vector<Move>& moves)const{
    if(nodes.empty())return true;
    int a=nodes.front(),c=g[a];assert(c>=0);
    const int home=homes[c];
    g[a]=-1;
    for(size_t i=1;i<nodes.size();++i){
      int p=nodes[i];assert(g[p]==c);
      auto r=search(a,home,g,true,p);
      if(r.dist[p]<0)return false;
      follow(moves,a,p,r,g);g[p]=-1;a=p;
    }
    auto r=search(a,home,g,true,home,nodes.size()==8);
    if(r.dist[home]<0)return false;
    follow(moves,a,home,r,g);
    return true;
  }
  vector<Move> retime(vector<Move> best,Clock::time_point end,Stats& st,uint32_t seed=0)const{
    auto packets=dissect(best);
    int steady=best.size();
    mt19937 rng(909072+seed);
    const auto rnd=[&](int x){return int(rng()%unsigned(x));};
    while(Clock::now()<end&&!packets.empty()){
      int have=packets.size(),l=rnd(have);
      if(rnd(3)==0){
        int b=rnd(have);
        if(packets[b].moves.size()>packets[l].moves.size())l=b;
      }
      int k=1,action=rnd(POST_MODE==1?3:POST_MODE==2?5:6);
      if(action!=0&&have>1){
        k=2+rnd(min(6,have)-1);
        l=clamp(l-rnd(k),0,have-k);
      }
      array<Route,6> order;
      array<vector<Move>,6> output;
      for(int j=0;j<k;++j)order[j]=packets[l+j].nodes;
      bool change=false;
      if(k==1){
        int m=order[0].size();if(m<2)continue;
        int a=rnd(m),b=rnd(m);if(a==b)continue;
        swap(order[0][a],order[0][b]);change=true;
      }else if(action<=2){
        int a=rnd(k),b=rnd(k);if(a==b)continue;
        if(a>b)swap(a,b);
        if(action==1)swap(order[a],order[b]);
        else rotate(order.begin()+a,order.begin()+a+1,order.begin()+b+1);
        change=true;
      }else{
        int a=rnd(k),b=rnd(k);if(a==b)continue;
        if(a>b)swap(a,b);
        if(g0[order[a][0]]!=g0[order[b][0]])continue;
        if(action==3){
          int i=rnd(order[a].size()),j=rnd(order[b].size());
          swap(order[a][i],order[b][j]);change=true;
        }else if(action==5){
          int donor=rnd(2)?a:b,recv=donor==a?b:a;
          if(int(order[recv].size())<POST_CAP){
            int i=rnd(order[donor].size()),j=rnd(order[recv].size()+1);
            order[recv].insert(order[recv].begin()+j,order[donor][i]);
            order[donor].erase(order[donor].begin()+i);
            change=true;
          }
        }else if(order[a].size()+order[b].size()<=POST_CAP){
          int f=rnd(2)?a:b,g=f==a?b:a;
          if(rnd(2))reverse(order[g].begin(),order[g].end());
          order[f].insert(order[f].end(),order[g].begin(),order[g].end());
          order[g].clear();change=true;
        }
      }
      if(!change)continue;
      ++st.post_trials;
      auto g=g0;
      for(int i=0;i<l;++i)for(int p:packets[i].nodes)g[p]=-1;
      int old=0,neu=0;bool ok=true;
      for(int i=0;i<k;++i){
        old+=packets[l+i].moves.size();
        if(!packet_path(order[i],g,output[i])){ok=false;break;}
        neu+=output[i].size();
      }
      if(!ok){++st.post_fail;continue;}
      if(neu<old || (POST_NEUTRAL&&neu==old&&rnd(6)==0)){
        ++st.post_keep;st.post_gain+=old-neu;steady+=neu-old;
        for(int i=0;i<k;++i)packets[l+i]={move(order[i]),move(output[i])};
        for(int i=k-1;i>=0;--i)if(packets[l+i].nodes.empty())packets.erase(packets.begin()+l+i);
      }
    }
    if(steady==int(best.size()))return best;
    vector<Move> out;out.reserve(steady);
    for(auto& p:packets)out.insert(out.end(),p.moves.begin(),p.moves.end());
    for(auto& p:packets)st.max_group=max(st.max_group,int(p.nodes.size()));
    assert(int(out.size())==steady);
    return out;
  }



  struct ParityReach {
    array<int16_t,2*V> dist,prev;
    array<uint8_t,2*V> dir,len;
  };
  int take_step(int p,int d,int z)const{
    while(z--&&p>=0)p=ray[p][d][0];
    return p;
  }
  ParityReach parity_search(int src,int goal,int ban_a,int ban_b,int payload,const Sheet& g,int needed=-2)const{
    ParityReach r;r.dist.fill(-1);
    int16_t q[2*V];q[0]=src*2;r.dist[q[0]]=0;
    int size=1;
    int goal_found=0;
    for(int j=0;j<size;++j){
      const int node=q[j],p=node/2;
      if(p==ban_a||p==ban_b)continue;
      if(p==goal && (needed==-1||needed==(node&1)||(needed==-2&&++goal_found==2)))break;
      int stride=1+(g[p]>=0);
      for(int d=0;d<4;++d)for(int z=0;z<stride;++z){
        int x=ray[p][d][z];if(x<0||(payload>=8&&g[x]>=0))continue;
        int y=2*x+((node&1)^1);if(r.dist[y]>=0)continue;
        r.dist[y]=r.dist[node]+1;r.prev[y]=node;r.dir[y]=d;r.len[y]=z+1;
        q[size++]=y;
      }
    }
    return r;
  }
  vector<Move> parity_route(int from,int to,const ParityReach& r,const Sheet& g)const{
    vector<Move> v;
    assert(r.dist[to]>=0);
    while(to!=from*2){int x=r.prev[to];v.push_back({short(x/2),uint8_t(g[x/2]>=0),r.dir[to],r.len[to]});to=x;}
    reverse(v.begin(),v.end());return v;
  }
  Sheet home_back(int h,const Sheet& g)const{
    Sheet dist;dist.fill(-1);dist[h]=0;
    short q[V];q[0]=h;int size=1;
    for(int j=0;j<size;++j){
       int u=q[j];
       for(int d=0;d<4;++d)for(int z=0;z<2;++z){
          int v=ray[u][d][z];if(v<0||dist[v]>=0||(z&&g[v]<0))continue;
          dist[v]=dist[u]+1;q[size++]=v;
       }
    }
    return dist;
  }
  vector<Move> finish_block(int p,int h,const Sheet& g,const Sheet& dist)const{
    vector<Move> a;
    while(p!=h){
       bool ok=false;
       for(int d=0;d<4&&!ok;++d)for(int z=0;z<=int(g[p]>=0);++z){
          int v=ray[p][d][z];if(v<0||dist[v]<0||dist[v]+1!=dist[p])continue;
          a.push_back({short(p),uint8_t(g[p]>=0),uint8_t(d),uint8_t(z+1)});p=v;ok=true;break;
       }
       assert(ok);
    }
    return a;
  }
  // Cache scope = same start ground and same list of <=8 optional pickups.
  // Board occupancy with mask removed is the only dynamic BFS dependency.
  struct WindowMemo {
     array<int8_t,V> index;
     unordered_map<uint64_t,ParityReach> parity;
     unordered_map<int,Sheet> home;
     Stats& st;
     WindowMemo(const Route& points,Stats& s):st(s) {
        index.fill(-1);parity.reserve(72);home.reserve(16);
        for(int i=0;i<int(points.size());++i){assert(i<8);index[points[i]]=i;}
     }
     unsigned bit(int p)const {assert(index[p]>=0);return 1u<<index[p];}
     template<class F>
     const ParityReach& reach(int p,int end,int payload,int condition,unsigned removed,F make){
        const uint64_t k=uint64_t(p) | (uint64_t(end+1)<<9) | (uint64_t(payload>=8)<<18)
            | (uint64_t(condition+2)<<19) | (uint64_t(removed)<<21);
        if(auto it=parity.find(k);it!=parity.end()){++st.bfs_hit;return it->second;}
        ++st.bfs_miss;
        return parity.emplace(k,make()).first->second;
     }
     template<class F>
     const Sheet& back(int h,unsigned removed,F make){
        const int key=h+(removed<<9);
        if(auto it=home.find(key);it!=home.end()){++st.bfs_hit;return it->second;}
        ++st.bfs_miss;
        return home.emplace(key,make()).first->second;
     }
  };
  struct MixedResult{vector<Move> ops;int split=-1;};
  MixedResult mixed_order(const Route& route,const Sheet& ground,int ca,int cb,bool allow_split,
                          Clock::time_point stop,bool shortcut=MIX_FAST,WindowMemo* memo=nullptr)const{
    if(route.empty()||route.size()>8)return {};
    const int ha=homes[ca],hb=homes[cb];
    int n=1,at=route.front(),cnt[2]={};++cnt[ground[at]==cb];
    auto g=ground;g[at]=-1;
    unsigned removed=memo?memo->bit(at):0;
    struct Item{int pat=-1;vector<Move> a;};
    array<Item,2> cur;
    cur[ground[at]==cb].pat=ground[at]==cb;
    const auto flip=[](int pat,int m){int r=0;for(int j=0;j<m;++j)r=(r<<1)|(pat>>j&1);return r;};
    for(size_t i=1;i<route.size();++i){
       if(Clock::now()>=stop)return {};
       const int u=route[i],k=g[u]==cb;
       if(g[u]!=ca&&g[u]!=cb)return {};
       // New pickups are appended at bottom, so the current bottom color is
       // unique. Before mixing, either parity has the same payload.
       int required=-2;
       if(shortcut) {
          required=-1;
          if(cnt[0]&&cnt[1]){int bottom=cur[0].pat>=0?0:1;required=(k!=bottom);}
       }
       const auto make=[&](){return parity_search(at,u,ha,hb,n,g,required);};
       optional<ParityReach> local;
       const auto& reach=memo?memo->reach(at,u,n,required,removed,make):local.emplace(make());
       array<Item,2> next;
       for(int p=0;p<=1;++p)if(reach.dist[2*u+p]>=0){
          auto piece=parity_route(at,2*u+p,reach,g);
          for(const auto& x:cur)if(x.pat>=0){
             int pat=k+2*(p?flip(x.pat,n):x.pat);
             if(popcount(unsigned(pat^(pat>>1))&((1u<<n)-1u))>1)continue;
             auto& y=next[pat&1];
             if(y.pat<0||x.a.size()+piece.size()<y.a.size()){
                 y.pat=pat;y.a=x.a;y.a.insert(y.a.end(),piece.begin(),piece.end());
             }
          }
       }
       cur=move(next);if(cur[0].pat<0&&cur[1].pat<0)return {};
       ++cnt[k];++n;at=u;g[u]=-1;if(memo)removed|=memo->bit(at);
    }
    if(!cnt[0]||!cnt[1])return {};
    optional<Sheet> taken_a,taken_b;
    const auto mka=[&](){return home_back(ha,g);}; const auto mkb=[&](){return home_back(hb,g);};
    const auto& a=memo?memo->back(ha,removed,mka):taken_a.emplace(mka());
    const auto& b=memo?memo->back(hb,removed,mkb):taken_b.emplace(mkb());
    optional<ParityReach> taken_r;
    const auto mkr=[&](){return parity_search(at,-1,ha,hb,n,g);};
    const auto& r=memo?memo->reach(at,-1,n,-2,removed,mkr):taken_r.emplace(mkr());
    MixedResult best;
    int cost=1000000;
    for(int c=0;c<=1;++c){
       int h=c?hb:ha,other=c?ha:hb;
       const auto& z=c?a:b;
       for(int p=0;p<=1;++p){
          int t=r.dist[2*h+p];
          if(t<0)continue;
          for(const auto& x:cur)if(x.pat>=0){
             int top=(x.pat>>(p?0:n-1))&1;
             vector<Move> extra;
             int go=h,flag=0;
             if(top!=c){
                if(!allow_split)continue;
                int bestd=20000,d=-1,step=-1;
                for(int j=0;j<4;++j)for(int l=1;l<=cnt[c]+1;++l){
                   int dest=take_step(h,j,l);
                   if(dest<0)break;
                   if(z[dest]>=0&&1+z[dest]<bestd){
                      bestd=1+z[dest];d=j;step=l;go=dest;
                   }
                }
                if(d<0)continue;
                extra.push_back({short(h),uint8_t(cnt[c]),uint8_t(d),uint8_t(step)});
                flag=1;
             }
             int total=int(x.a.size())+t+z[go]+flag;
             if(total>=cost)continue;
             cost=total;
             auto route_tail=parity_route(at,2*h+p,r,g);
             auto finish=finish_block(go,other,g,z);
             best.ops=x.a;
             best.ops.insert(best.ops.end(),route_tail.begin(),route_tail.end());
             best.ops.insert(best.ops.end(),extra.begin(),extra.end());
             best.ops.insert(best.ops.end(),finish.begin(),finish.end());
             assert(int(best.ops.size())==cost);
             best.split=flag;
          }
       }
    }
    return best;
  }

  MixedResult exact_pickup_order(const Route& place,const Sheet& ground,int ca,int cb,int bound,
                                 Clock::time_point stop, WindowMemo* memo=nullptr)const{
    const int m=place.size(),ha=homes[ca],hb=homes[cb],all=(1<<m)-1;
    if(m<2||m>6||bound<m+1)return {};
    vector<int16_t> dp((all+1)*m,29999);vector<int8_t> par((all+1)*m,-1);
    int bb=0;
    for(int i=0;i<m;++i){
       dp[(1<<i)*m+i]=0;
       bb|=int(ground[place[i]]==cb)<<i;
    }
    for(int mask=1;mask<all;++mask){
       if((mask&7)==1&&Clock::now()>=stop)return {};
       const int cnt=popcount(unsigned(mask)),pending=all^mask;
       Sheet cells=ground;
       for(unsigned h=mask;h;h&=h-1)cells[place[countr_zero(h)]]=-1;
       const bool mono=(mask&bb)==0||(mask&bb)==mask;
       for(unsigned h=mask;h;h&=h-1){
          int v=countr_zero(h),p=place[v],old=dp[mask*m+v];
          if(old+m-cnt+2>=bound)continue;
          array<int8_t,V> wanted;wanted.fill(-1);
          for(unsigned z=pending;z;z&=z-1){
             const int i=countr_zero(z);
             wanted[place[i]]=i;
          }
          array<int16_t,2*V> dst;dst.fill(-1);
          short q[2*V];q[0]=2*p;dst[q[0]]=0;int size=1;unsigned todo=pending;
          for(int i=0;i<size&&todo;++i){
             int loc=q[i]/2,parity=q[i]&1;
             int step=dst[q[i]];
             if(step+old+m-cnt+1>=bound)break;
             const int node=wanted[loc];
             if(node>=0 && (todo>>node&1) && (mono||parity==(((bb>>v)^(bb>>node))&1))){
                todo^=1u<<node;
                const int to=(mask|(1<<node))*m+node;
                if(old+step<dp[to])dp[to]=old+step,par[to]=v;
             }
             for(int d=0;d<4;++d)for(int z=0;z<=int(cells[loc]>=0);++z){
                int u=ray[loc][d][z];if(u<0||u==ha||u==hb)continue;
                int idx=2*u+(parity^1);if(dst[idx]>=0)continue;
                dst[idx]=step+1;q[size++]=idx;
             }
          }
       }
    }
    MixedResult best;
    for(int i=0;i<m;++i){
       if(Clock::now()>=stop)break;
       if(dp[all*m+i]+2>=bound)continue;
       Route route;
       int mask=all,v=i;
       while(mask){
          route.push_back(place[v]);int u=par[mask*m+v];mask^=1<<v;v=u;
       }
       reverse(route.begin(),route.end());
       auto x=mixed_order(route,ground,ca,cb,true,stop,MIX_FAST,memo);
       if(!x.ops.empty()&&int(x.ops.size())<bound){bound=x.ops.size();best=move(x);}
    }
    return best;
  }

  // All non-member slimes keep their exact height and order at the boundary.
  bool boundary_ok(const Sheet& start,const Sheet& target,const vector<Move>& moves)const{
    array<uint32_t,V> board{};
    array<int8_t,V> home;home.fill(-1);
    for(int p=0;p<s;++p)if(start[p]>=0)board[p]=uint32_t(start[p]+1);
    for(int c=0;c<K;++c)home[homes[c]]=c+1;
    auto height=[](uint32_t w){return (bit_width(w)+3)/4;};
    auto pop=[&](int p){
       if(home[p]<0)return;
       uint32_t& word=board[p];
       while(word){
          auto b=4*(height(word)-1);
          if(int(word>>b)!=home[p])break;
          word&=(uint32_t(1)<<b)-1;
       }
    };
    for(const auto m:moves){
       int u=m.p;if(u<0||u>=s||m.d>=4||m.k>=height(board[u])||!m.z||m.z>m.k+1)return false;
       int v=take_step(u,m.d,m.z);if(v<0)return false;
       int h=height(board[u]),g=height(board[v]),cnt=h-m.k;
       if(g+cnt>8)return false;
       const uint32_t w=board[u];
       for(int j=0;j<cnt;++j)board[v]|=((w>>(4*(h-1-j)))&15u)<<(4*(g+j));
       board[u]&=(uint32_t(1)<<(4*m.k))-1;
       pop(u);pop(v);
    }
    for(int i=0;i<s;++i)if(board[i]!=(target[i]<0?0u:uint32_t(target[i]+1)))return false;
    return true;
  }
  using Arcs=bitset<1600>;
  Arcs footprint(const vector<Move>& route)const{
     Arcs s;
     for(const auto& a:route){
        int from=a.p;
        for(int z=0;z<a.z;++z){
           int next=ray[from][a.d][0];
           int low=min(next,from);
           s[4*low+(next-from==n||from-next==n)]=true;
           from=next;
        }
     }
     return s;
  }
  struct Unit{Route nodes;vector<Move> ops;bool mixed=false;int split=0;};

  struct Timed {
     Unit u;
     bitset<V> needs,blocks,near,points;
     vector<uint8_t> pickup;
  };
  Timed dependencies(Unit x)const{
     Timed a;a.u=move(x);
     for(int p:a.u.nodes)a.points[p]=true;
     int carrying=0;bitset<V> got;
     for(auto m:a.u.ops){
        int to=take_step(m.p,m.d,m.z);
        bool pick=a.points[m.p]&&!got[m.p]&&m.k==0;
        a.pickup.push_back(pick);
        if(pick){got[m.p]=true;++carrying;}
        if(m.z>=2&&!a.points[m.p])a.needs[m.p]=true;
        if(carrying==8)a.blocks[to]=true;
        a.near[m.p]=a.near[to]=true;
        for(int d=0;d<4;++d)for(int p:{int(m.p),to})if(ray[p][d][0]>=0)a.near[ray[p][d][0]]=true;
     }
     assert(got==a.points);
     return a;
  }
  Timed adapt_timetable(const Timed& prior,Sheet& g)const{
     auto a=prior;
     for(int i=0;i<int(a.u.ops.size());++i){
        auto& m=a.u.ops[i];
        if(a.pickup[i]){
           assert(g[m.p]>=0);g[m.p]=-1;
        }
        m.k=uint8_t(g[m.p]>=0);
        if(m.z>m.k+1)abort();
     }
     return a;
  }
  vector<Move> support_timetable(const vector<Move>& input,Clock::time_point end,Stats& st,
                                 uint32_t seed,int attempts=-1,int kind=SCHEDULE_MODE)const{
     auto original=dissect(input);
     vector<Timed> schedule;
     for(auto& u:original)schedule.push_back(dependencies({move(u.nodes),move(u.moves)}));
     mt19937 gen(seed);
     auto rnd=[&](int q){return int(gen()%q);};
     bitset<V> original_live;for(int p=0;p<s;++p)if(g0[p]>=0)original_live[p]=true;
     vector<Sheet> prefix;
     vector<bitset<V>> alive;
     vector<int> order;
     int attempts_done=0;
     auto rebuild=[&](){
         prefix.clear();alive.clear();
         prefix.push_back(g0);alive.push_back(original_live);
         for(auto& a:schedule){
            auto n=prefix.back();for(int i:a.u.nodes)n[i]=-1;
            prefix.push_back(n);alive.push_back(alive.back()&~a.points);
         }
     };
     rebuild();
     for(int iter=0;Clock::now()<end&&(attempts<0||iter<attempts);++iter){
         if(schedule.size()<2)break;
         int n0=schedule.size(),i=rnd(n0),j=rnd(n0);
         if(iter%2==0){
            int a=rnd(n0);
            if(schedule[a].u.ops.size()>schedule[i].u.ops.size())i=a;
         }
         if(i==j)continue;
         const int lo=min(i,j),hi=max(i,j),len=hi-lo+1;
         order.resize(len);iota(order.begin(),order.end(),lo);
         const bool swap0=iter%4==0;
         if(swap0)swap(order.front(),order.back());
         else if(i<j)rotate(order.begin(),order.begin()+1,order.end());
         else rotate(order.begin(),order.end()-1,order.end());
         array<bool,V> ignored{};
         (void)ignored;
         auto g=prefix[lo];
         auto left=alive[lo];
         int before=0,after=0;
         for(int q=lo;q<=hi;++q)before+=schedule[q].u.ops.size();
         vector<optional<Timed>> changed(len);
         bool ok=true, any=false;
         ++attempts_done;++st.schedule_trials;
         for(int q=0;q<len;++q){
            if((q&7)==0&&Clock::now()>=end){ok=false;break;}
            const Timed& a=schedule[order[q]];
            const bool split=(a.needs&~left).any()||(a.blocks&left).any();
            const auto extra=left&~alive[order[q]];
            const auto absence=alive[order[q]]&~left;
            // Presence enables leaps. Absence can enable high-payload landings.
            const bool relevant=(extra&a.near).any()||(a.u.nodes.size()==8&&(absence&a.near).any());
            if(split||order[q]==i||(kind==2)||(kind!=3&&relevant)){
               auto work=g;
               Unit z{a.u.nodes,{}};
               ++st.schedule_rebuild;
               if(!packet_path(z.nodes,work,z.ops)){ok=false;break;}
               if(split||z.ops.size()<a.u.ops.size()){
                  const int net=int(a.u.ops.size())-int(z.ops.size());
                  st.schedule_routegain+=max(0,net);
                  changed[q]=dependencies(move(z));any=true;
               }
            }
            after+=int(changed[q]?changed[q]->u.ops.size():a.u.ops.size());
            for(int p:a.u.nodes)g[p]=-1;
            left&=~a.points;
         }
         if(!ok||!any||after>=before)continue;
         auto restore=prefix[lo];
         vector<Timed> out;out.reserve(len);
         vector<Move> proof;
         for(int q=0;q<len;++q){
            Timed u=adapt_timetable(changed[q]?*changed[q]:schedule[order[q]],restore);
            proof.insert(proof.end(),u.u.ops.begin(),u.u.ops.end());
            out.push_back(move(u));
         }
         assert(restore==prefix[hi+1]);
         if(!boundary_ok(prefix[lo],prefix[hi+1],proof))abort();
         ++st.schedule_accept;st.schedule_gain+=before-after;st.schedule_maxspan=max(st.schedule_maxspan,len);
         move(out.begin(),out.end(),schedule.begin()+lo);rebuild();
     }
     vector<Move> final;
     for(const auto& a:schedule)final.insert(final.end(),a.u.ops.begin(),a.u.ops.end());
     return final;
  }
  // Reverse distance, not allowing the still-loaded color to arrive at its
  // home before the remaining designated pickups.
  Sheet staged_back(int h,const Sheet& g,int forbidden)const{
     Sheet dist;dist.fill(-1);dist[h]=0;
     short q[V];q[0]=h;int end=1;
     for(int i=0;i<end;++i){
        int u=q[i];
        for(int d=0;d<4;++d)for(int z=0;z<2;++z){
           int v=ray[u][d][z];
           if(v<0||v==forbidden||dist[v]>=0||(z&&g[v]<0))continue;
           dist[v]=dist[u]+1;q[end++]=v;
        }
     }
     return dist;
  }
  MixedResult staged_order(const Route& prefix,const Route& suffix,const Sheet& before,
                           int first,int last,int bound,Clock::time_point end)const{
     const int ha=homes[first],hb=homes[last];
     if(prefix.size()<2 || suffix.empty() || prefix.size()>8)return {};
     int at=prefix.front(),n=1,cntA=before[at]==first,cntB=1-cntA;
     auto g=before;g[at]=-1;
     struct Payload{int pattern=-1;vector<Move> ops;};
     array<Payload,2> path;path[cntB].pattern=cntB;
     auto reversed=[](int p,int len){
        int out=0;for(int j=0;j<len;++j)out=(out<<1)|(p>>j&1);
        return out;
     };
     for(int i=1;i<int(prefix.size());++i){
        if(Clock::now()>=end)return {};
        const int v=prefix[i],k=g[v]==last;
        if(g[v]!=first&&g[v]!=last)return {};
        int required=-1;
        if(cntA&&cntB)required=k!=(path[0].pattern>=0?0:1);
        const auto a=parity_search(at,v,ha,hb,n,g,required);
        array<Payload,2> next;
        for(int parity=0;parity<2;++parity)if(a.dist[2*v+parity]>=0){
           auto leg=parity_route(at,2*v+parity,a,g);
           for(const auto& opt:path)if(opt.pattern>=0){
              const int p=k+2*(parity?reversed(opt.pattern,n):opt.pattern);
              if(popcount(unsigned(p^(p>>1))&((1u<<n)-1u))>1)continue;
              auto& dst=next[p&1];
              if(dst.pattern<0||opt.ops.size()+leg.size()<dst.ops.size()){
                 dst=opt; dst.pattern=p;dst.ops.insert(dst.ops.end(),leg.begin(),leg.end());
              }
           }
        }
        if(next[0].pattern<0&&next[1].pattern<0)return {};
        path=move(next);g[v]=-1;at=v;++n;cntA+=k==0;cntB+=k==1;
     }
     if(!cntA||!cntB||cntB+suffix.size()>8)return {};
     // Suffix all starts at the identical state just after the first remaining
     // pickup. Thus price where the boosted split lands by reverse distance.
     const int join=suffix.front();
     if(g[join]!=last)return {};
     const auto to_join=staged_back(join,g,hb);
     const auto reach=parity_search(at,-1,ha,hb,n,g);
     int land=-1,tag=-1,bsplit=0,cost=INT_MAX/4;
     const Payload* use=nullptr;
     Move launch{};
     for(int p=0;p<2;++p)if(reach.dist[2*ha+p]>=0){
         for(const auto& z:path)if(z.pattern>=0){
            const bool need_split=(z.pattern>>(p?0:n-1))&1;
            const int base=z.ops.size()+reach.dist[2*ha+p];
            if(!need_split){
               if(to_join[ha]>=0&&base+to_join[ha]<cost){
                  land=ha;tag=2*ha+p;cost=base+to_join[ha];bsplit=0;use=&z;
               }
            }else{
               for(int d=0;d<4;++d)for(int l=1;l<=cntA+1;++l){
                  const int q=take_step(ha,d,l);if(q<0)break;
                  if(to_join[q]>=0&&base+1+to_join[q]<cost){
                     land=q;tag=2*ha+p;cost=base+1+to_join[q];bsplit=1;use=&z;
                     launch={short(ha),uint8_t(cntA),uint8_t(d),uint8_t(l)};
                  }
               }
            }
         }
     }
     if(land<0||cost+int(suffix.size())>=bound)return {};
     auto seq=use->ops;
     auto a=parity_route(at,tag,reach,g);
     seq.insert(seq.end(),a.begin(),a.end());
     if(bsplit)seq.push_back(launch);
     a=finish_block(land,join,g,to_join);
     seq.insert(seq.end(),a.begin(),a.end());assert(int(seq.size())==cost);
     int block=cntB+1;g[join]=-1;at=join;
     for(int j=1;j<int(suffix.size());++j){
        const int q=suffix[j];if(g[q]!=last||Clock::now()>=end)return {};
        auto rp=search(at,hb,g,true,q);
        if(rp.dist[q]<0||int(seq.size())+rp.dist[q]+int(suffix.size())-j>=bound)return {};
        follow(seq,at,q,rp,g);g[q]=-1;at=q;++block;
     }
     auto tail=search(at,hb,g,true,hb,block==8);
     if(tail.dist[hb]<0||int(seq.size())+tail.dist[hb]>=bound)return {};
     follow(seq,at,hb,tail,g);
     return {move(seq),bsplit};
  }
  static uint32_t reversed_stack(uint32_t x,int n){
     x=((x&0x0f0f0f0fu)<<4)|((x&0xf0f0f0f0u)>>4);
     return __builtin_bswap32(x)>>(4*(8-n));
  }
  ParityReach event_reach(int p,const Sheet& g,int n,uint32_t word,const array<uint8_t,V>& home,int left)const{
     ParityReach r;r.dist.fill(-1);
     const int top=word>>(4*(n-1)),bottom=word&15u;
     int16_t q[2*V];q[0]=2*p;r.dist[2*p]=0;int size=1;
     for(int i=0;i<size;++i){
        const int u=q[i],v=u/2,par=u&1,steps=r.dist[u];
        if(steps>=left)break;
        // On meeting a home that can desummon the upper run, the entire
        // state changes; this is an event, not a traversable BFS vertex.
        if(steps&&int(home[v])==(par?bottom:top))continue;
        const int stride=1+int(g[v]>=0);
        for(int d=0;d<4;++d)for(int s0=0;s0<stride;++s0){
           const int w=ray[v][d][s0];
           if(w<0||(n==8&&g[w]>=0))continue;
           const int key=2*w+(par^1);
           if(r.dist[key]>=0)continue;
           r.dist[key]=steps+1;r.prev[key]=u;r.dir[key]=d;r.len[key]=s0+1;q[size++]=key;
        }
     }
     return r;
  }
  vector<Move> cargo_beam(const Route& points,const Sheet& before,int bound,Clock::time_point end,
                          Stats& st,int width=16)const{
     const unsigned n=points.size();
     if(n<2||n>8||bound<2)return {};
     const unsigned all=(1u<<n)-1;
     array<uint8_t,V> home{};
     bitset<12> colors;
     for(int q:points){assert(before[q]>=0);colors[before[q]]=true;}
     vector<int> hs;
     for(int c=0;c<K;++c)if(colors[c]){hs.push_back(homes[c]);home[homes[c]]=c+1;}
     if(hs.size()>3)return {};
     struct Node {
        uint32_t word=0;
        int p=-1,cost=0,lower=0;
        unsigned used=0;
        vector<Move> path;
        uint64_t sig()const{return word|(uint64_t(used)<<32)|(uint64_t(p+1)<<40);}
     };
     array<vector<Node>,17> layers;layers[0].emplace_back();
     vector<Move> answer;
     for(int grade=0;grade<int(2*n);++grade){
        if(Clock::now()>=end)break;
        auto& tab=layers[grade];
        auto order=[](const Node& a,const Node& b){return tuple{a.lower,a.cost,a.sig()}<tuple{b.lower,b.cost,b.sig()};};
        sort(tab.begin(),tab.end(),order);
        unordered_set<uint64_t> considered;considered.reserve(width*2);
        int expanded=0;
        for(auto& a:tab){
           if(expanded>=width||Clock::now()>=end)break;
           if(a.cost+1>=bound||!considered.insert(a.sig()).second)continue;
           ++expanded;++st.cargo_states;
           auto ground=before;
           for(unsigned q=a.used;q;q&=q-1)ground[points[countr_zero(q)]]=-1;
           auto push=[&](uint32_t w,int p,unsigned mask,const vector<Move>& m0,optional<Move> last={}){
              int cost=a.cost+m0.size()+last.has_value();
              if(cost>=bound)return;
              Node z{w,w?p:-1,cost,0,mask,{}};
              int estimate=0;
              if(w){
                 int h=level(w);
                 const int v1=(w&15u)-1,v2=(w>>(4*(h-1)))-1;
                 estimate+=3*min(d0[v1][p],d0[v2][p]);
              }
              for(unsigned rest=all^mask;rest;rest&=rest-1){
                 int q=points[countr_zero(rest)];
                 estimate+=max(0,int(d0[before[q]][q]))/(n<=4?2:4);
              }
              z.lower=cost*10+estimate;
              int rank=2*popcount(mask)-level(w);assert(rank>grade&&rank<=int(2*n));
              z.path=a.path;z.path.insert(z.path.end(),m0.begin(),m0.end());if(last)z.path.push_back(*last);
              if(rank==int(2*n)){bound=cost;answer=move(z.path);return;}
              layers[rank].push_back(move(z));
           };
           if(!a.word){
               for(unsigned q=all^a.used;q;q&=q-1){
                  int j=countr_zero(q),p=points[j];
                  push(ground[p]+1,p,a.used|(1u<<j),{});
               }
               continue;
           }
           int height=level(a.word);
           const auto r=event_reach(a.p,ground,height,a.word,home,bound-a.cost-1);
           const uint32_t flips[2]={a.word,reversed_stack(a.word,height)};
           if(height<8)for(unsigned q=all^a.used;q;q&=q-1){
              int j=countr_zero(q),p=points[j];
              for(int k=0;k<2;++k){
                 int dst=2*p+k;if(r.dist[dst]<0||a.cost+r.dist[dst]>=bound)continue;
                 auto path=parity_route(a.p,dst,r,ground);
                 push((flips[k]<<4)|(ground[p]+1),p,a.used|(1u<<j),path);
              }
           }
           for(int h:hs)for(int k=0;k<2;++k){
              const int dst=2*h+k;if(r.dist[dst]<0||a.cost+r.dist[dst]>=bound)continue;
              auto w=flips[k],u=unwrap(w,home[h]);
              if(u!=w){
                 const auto x=parity_route(a.p,dst,r,ground);
                 push(u,h,a.used,x);continue;
              }
              int keep=0;for(auto x=w;x&&int(x&15)==home[h];x>>=4)++keep;
              if(!keep||keep>=height)continue;
              const auto x=parity_route(a.p,dst,r,ground);
              const auto flying=reversed_stack(w>>(4*keep),height-keep);
              for(int d=0;d<4;++d)for(int l=1;l<=keep+1;++l){
                 const int q=take_step(h,d,l);if(q<0)break;
                 if(height-keep+int(ground[q]>=0)>8)continue;
                 push(unwrap(flying,home[q]),q,a.used,x,Move{short(h),uint8_t(keep),uint8_t(d),uint8_t(l)});
              }
           }
        }
     }
     return answer;
  }

  struct Window {vector<Unit> put;int gain=0,split=0,partial=0;};
  Window price_window(const Sheet& before,const vector<Unit>& a,int lo,int hi,int mode,Clock::time_point end,Stats& st,bool shortcut=MIX_FAST,bool cache=WINDOW_CACHE,bool stage=STAGE_MIX)const{
    Window best;
    Sheet after=before;
    int old=0;
    for(int i=lo;i<=hi;++i){old+=a[i].ops.size();for(int p:a[i].nodes)after[p]=-1;}
    const int ca=g0[a[lo].nodes[0]],cb=g0[a[hi].nodes[0]];
    struct Pairing {Route left,right,lrest,rrest;bool partial;};
    vector<Pairing> trial;
    const Route &u=a[lo].nodes,&v=a[hi].nodes;
    if(u.size()+v.size()<=8)trial.push_back({u,v,{},{},false});
    if(mode==3&&u.size()+v.size()>8){
       // Leave real same-color packets, not one-by-one surrogates.
       int a0=min(4,int(u.size())),b0=min(8-a0,int(v.size()));
       a0=min(8-b0,int(u.size()));
       auto take=[](const Route& s,int n,bool tail){
          int m=s.size();
          if(tail)return pair{Route(s.end()-n,s.end()),Route(s.begin(),s.begin()+m-n)};
          return pair{Route(s.begin(),s.begin()+n),Route(s.begin()+n,s.end())};
       };
       for(int k=0;k<4;++k){
          auto [a,b]=take(u,a0,k&1);
          auto [c,d]=take(v,b0,k&2);
          bool dup=false;
          for(auto& x:trial)if(x.left==a&&x.right==c){dup=true;break;}
          if(!dup)trial.push_back({move(a),move(c),move(b),move(d),true});
       }
    }
    if(stage){
       if(u.size()+v.size()>=3){
          vector<Route> pure;for(int i=lo+1;i<hi;++i)pure.push_back(a[i].nodes);
          for(int order=0;order<2 && Clock::now()<end;++order){
             const auto &done=order?v:u,&cont=order?u:v;
             const int c0=order?cb:ca,c1=order?ca:cb;
             const int bmax=min(8-int(done.size()),int(cont.size())-1);
             if(bmax<=0)continue;
             // Change which pickup belongs before/after first home, rather than
             // setting leftover slimes aside as an independent same-color trip.
             for(int late=0;late<2&&Clock::now()<end;++late){
                Sheet g=before;vector<Unit> rest;int rs=0;bool ok=true;
                if(late)for(const auto& x:pure){
                   Unit q{x,{}};
                   if(!packet_path(x,g,q.ops)){ok=false;break;}
                   rs+=q.ops.size();rest.push_back(move(q));
                }
                if(!ok)continue;
                for(int var=0;var<4&&Clock::now()<end;++var){
                   Route seq=cont;
                   if(var&2)reverse(seq.begin(),seq.end());
                   int nt=(var&1)?min(3,bmax):1;
                   if(nt==1&&(var&1))continue;
                   Route first0(seq.begin(),seq.begin()+nt),last(seq.begin()+nt,seq.end());
                   first0.insert(first0.end(),done.begin(),done.end());
                   ++st.stage_trials;
                   auto x=staged_order(first0,last,g,c0,c1,old-rs-best.gain,end);
                   if(x.ops.empty()&&var==0&&Clock::now()<end){
                      rotate(first0.begin(),first0.begin()+nt,first0.end());
                      ++st.stage_trials;
                      x=staged_order(first0,last,g,c0,c1,old-rs-best.gain,end);
                   }
                   if(x.ops.empty())continue;
                   ++st.stage_completions;
                   Route all=first0;all.insert(all.end(),last.begin(),last.end());
                   vector<Unit> kept=rest;
                   int total=rs+x.ops.size();
                   kept.push_back({all,move(x.ops),true,x.split});
                   if(!late){
                      Sheet a0=g;
                      for(int t:all)a0[t]=-1;
                      for(const auto& p:pure){
                         Unit q{p,{}};if(!packet_path(p,a0,q.ops)){total=old+1;break;}
                         total+=q.ops.size();kept.push_back(move(q));
                      }
                   }
                   if(old-total<=best.gain)continue;
                   vector<Move> out;
                   for(const auto& w:kept)out.insert(out.end(),w.ops.begin(),w.ops.end());
                   if(!boundary_ok(before,after,out))abort();
                   best={move(kept),old-total,x.split,2};
                }
             }
          }
       }
    }

    for(const auto& pair:trial){
       const int cap=pair.partial?5:9;
       Route all=pair.left;all.insert(all.end(),pair.right.begin(),pair.right.end());
       vector<Route> pure;
       if(!pair.lrest.empty())pure.push_back(pair.lrest);
       for(int i=lo+1;i<hi;++i)pure.push_back(a[i].nodes);
       if(!pair.rrest.empty())pure.push_back(pair.rrest);
       for(int late:{0,1}){
          Sheet start=before;
          vector<Unit> rest;
          int remainder=0,okay=1;
          if(late)for(const auto& nodes:pure){
              Unit q{nodes,{}};
              if(!packet_path(q.nodes,start,q.ops)){okay=0;break;}
              remainder+=q.ops.size();rest.push_back(move(q));
          }
          if(!okay)continue;
          optional<WindowMemo> memo;
          if(cache) memo.emplace(all,st);
          for(int v=0;v<cap+int(mode>=4&&all.size()<=6&&!late)&&Clock::now()<end;++v){
              Route X=pair.left,Y=pair.right;
              if(v&1)swap(X,Y);
              if(v&2)reverse(X.begin(),X.end());
              if(v&4)reverse(Y.begin(),Y.end());
              Route ord=X;
              if(v==8&&X.size()+Y.size()>=3)ord.insert(ord.end()-1,Y.begin(),Y.end());
              else ord.insert(ord.end(),Y.begin(),Y.end());
              ++st.mix_trials;st.part_trials+=pair.partial;
              const bool dp=v==cap;
              if(dp)++st.exact_mix;
              auto r=dp?exact_pickup_order(all,start,ca,cb,old-remainder-best.gain,end, memo?&*memo:nullptr)
                        :mixed_order(ord,start,ca,cb,mode>=2,end,shortcut,memo?&*memo:nullptr);
              if(r.ops.empty())continue;
              ++st.mix_complete;
              vector<Unit> whole=rest;
              int sum=remainder+r.ops.size();
              Unit mixed{all,move(r.ops),true,r.split};
              if(late)whole.push_back(move(mixed));
              else{
                  whole.push_back(move(mixed));Sheet g=start;
                  for(int p:all)g[p]=-1;
                  for(const auto& nodes:pure){
                     Unit q{nodes,{}};
                     if(!packet_path(q.nodes,g,q.ops)){sum=old+1;break;}
                     sum+=q.ops.size();whole.push_back(move(q));
                  }
              }
              if(old-sum<=best.gain)continue;
              vector<Move> test;
              for(const auto& q:whole)test.insert(test.end(),q.ops.begin(),q.ops.end());
              if(!boundary_ok(before,after,test))abort();
              best={move(whole),old-sum,r.split,int(pair.partial)};st.exact_mix_keep+=dp;
          }
       }
    }
    if constexpr(CARGO_BEAM){
       Route group;
       bitset<12> colors;
       for(int i=lo;i<=hi;++i)for(int v:a[i].nodes){
          group.push_back(v);colors[g0[v]]=true;
       }
       if(group.size()<=8 && colors.count()<=3 && (hi-lo<=2) && Clock::now()<end){
          ++st.cargo_trials;
          auto deadline=min(end,Clock::now()+chrono::microseconds(4400));
          auto r=cargo_beam(group,before,old-best.gain,deadline,st,CARGO_BEAM==1?12:24);
          if(!r.empty()){
             if(!boundary_ok(before,after,r))abort();
             const int gain=old-r.size();
             best={{Unit{group,move(r),true,0}},gain,0,3};
          }
       }
    }
    return best;
  }

  vector<Move> mixed_retime(const vector<Move>& solution,Clock::time_point end,Stats& st,uint32_t seed)const{
    const auto org=dissect(solution);
    vector<Unit> a;for(auto& p:org)a.push_back({p.nodes,p.moves});
    mt19937 rnd(seed);
    int accepted_total=0;
    for(int batch=0;batch<24&&Clock::now()<end;++batch){
      struct Pick{int s,t,merit;};vector<Pick> menu;
      vector<Arcs> arc(a.size());for(size_t i=0;i<a.size();++i)arc[i]=footprint(a[i].ops);
      for(int i=0;i<(int)a.size();++i)for(int j=i+1;j<(int)a.size()&&j<i+7;++j){
         if(a[j].mixed||a[i].mixed)break;
         int c=g0[a[i].nodes[0]],d=g0[a[j].nodes[0]];
         if(c==d||(!STAGE_MIX&&MIX_KIND!=3&&a[i].nodes.size()+a[j].nodes.size()>8))continue;
         int shared=(arc[i]&arc[j]).count();
         int u=a[i].nodes.back(),v=a[j].nodes.back(),spread=abs(u/n-v/n)+abs(u%n-v%n);
         if(shared==0&&spread>2)continue;
         int key=shared*110-spread*10-8*(j-i)+rnd()%53;
         if(a[i].nodes.size()+a[j].nodes.size()>8)key-=65;
         if(key<0)continue;
         menu.push_back({i,j,key});
      }
      if(batch==0)st.mix_windows+=menu.size();
      sort(menu.begin(),menu.end(),[](const auto& a,const auto& b){return a.merit>b.merit;});
      if(menu.empty())break;
      bool anything=false;
      // Advance the top of the priority list between deterministic restarts.
      const int base=min((int)menu.size()-1,batch*7);
      for(int pick=base;pick<int(menu.size())&&pick<base+18;++pick){
        if(Clock::now()>=end)break;
        const auto sw=menu[pick];int lo=sw.s,hi=sw.t;
        Sheet before=g0;
        for(int i=0;i<lo;++i)for(int z:a[i].nodes)before[z]=-1;
        auto decision=price_window(before,a,lo,hi,MIX_KIND,end,st);
        auto& replacement=decision.put;
        const int gain=decision.gain,chosen_split=decision.split;
        if(gain>0){
            if(decision.partial==2){++st.stage_accept;st.stage_gain+=gain;}
            if(decision.partial==3){++st.cargo_kept;st.cargo_gain+=gain;}
            st.mix_gain+=gain;st.mix_accept++;st.mix_split+=chosen_split;st.part_accept+=decision.partial;
            a.erase(a.begin()+lo,a.begin()+hi+1);
            a.insert(a.begin()+lo,make_move_iterator(replacement.begin()),make_move_iterator(replacement.end()));
            anything=true;accepted_total+=gain;
            break;
        }
      }
      if(!anything&&base>=int(menu.size())-3)break;
    }
    vector<Move> result;
    result.reserve(solution.size()-accepted_total);
    for(auto& u:a)result.insert(result.end(),u.ops.begin(),u.ops.end());
    assert(result.size()+accepted_total==solution.size());
    return result;
  }

    // This set stores the same 64-bit surrogate state keys as unordered_set.
  // Iteration order is never read: accepted/expanded state order is unchanged.
  struct StampSet {
      vector<uint64_t> word;
      vector<unsigned> when;
      unsigned stamp=1;
      size_t count=0;
      explicit StampSet(size_t n=0){
         size_t p=bit_ceil(max(size_t(64),2*n));word.resize(p);when.resize(p);
      }
      void clear(){
         if(++stamp==0){fill(when.begin(),when.end(),0);stamp=1;}
         count=0;
      }
      bool insert(uint64_t id) {
         if(count*2>=when.size()){
            auto prev=move(word);auto prev_when=move(when);
            word.resize(prev.size()*2);when.assign(prev.size()*2,0);
            count=0;for(size_t i=0;i<prev.size();++i)if(prev_when[i]==stamp)insert(prev[i]);
         }
         size_t p=id&(when.size()-1);
         while(when[p]==stamp){if(word[p]==id)return false;p=(p+1)&(when.size()-1);}
         word[p]=id;when[p]=stamp;++count;return true;
      }
  };

  using Packed=array<uint32_t,V>;
  using LongArc=array<array<short,8>,4>;
  using PatchMap=array<LongArc,V>;
  static int level(uint32_t v){return (bit_width(v)+3)/4;}
  static uint32_t unwrap(uint32_t a,int c){
     if(c)while(a>0&&int(a>>(4*(level(a)-1)))==c)
        a&=(uint32_t(1)<<(4*(level(a)-1)))-1;
     return a;
  }
  static pair<uint32_t,uint32_t> flip_move(uint32_t a,uint32_t b,int k,int ca,int cb){
     int d=level(b)*4;
     if constexpr(PATCH_SPEED&1){
        const int h=level(a),sh=4*(8-h+k);
        uint32_t u=a>>(4*k);
        u=((u&0x0f0f0f0fu)<<4)|((u&0xf0f0f0f0u)>>4);
        b|=(__builtin_bswap32(u)>>sh)<<d;
     }else for(int i=level(a)-1;i>=k;--i,d+=4)
        b|=((a>>(4*i))&15u)<<d;
     a&=(uint32_t(1)<<(k*4))-1;
     return {unwrap(a,ca),unwrap(b,cb)};
  }
  PatchMap patch_map()const{
     PatchMap z;
     for(int p=0;p<s;++p)for(int d=0;d<4;++d)
        for(int l=0;l<8;++l)z[p][d][l]=(l==0?ray[p][d][0]:(z[p][d][l-1]<0?-1:ray[z[p][d][l-1]][d][0]));
     return z;
  }
  void actual_apply(Packed& x,Move m,const PatchMap& ar,const array<int8_t,V>& home)const{
     assert(m.p>=0&&m.p<s&&m.k<level(x[m.p])&&m.d<4&&m.z>0&&m.z<=m.k+1);
     int q=ar[m.p][m.d][m.z-1];
     assert(q>=0&&level(x[q])+level(x[m.p])-m.k<=8);
     tie(x[m.p],x[q])=flip_move(x[m.p],x[q],m.k,home[m.p],home[q]);
  }
  static optional<pair<uint32_t,uint32_t>> predecessor(uint32_t u,uint32_t v,int z,int cu,int cv,
                                                        int removed_u,int removed_v,int moved){
     const int ku=level(u),gv=level(v),k=ku+removed_u,end=gv+removed_v;
     if(removed_u<0||removed_v<0||(!cu&&removed_u)||(!cv&&removed_v)
        ||end>8||k+moved>8||moved>end||moved<max(1,removed_v)||z>k+1)return nullopt;
     uint32_t a=u,b=v;
     for(int i=0;i<removed_u;++i)a|=uint32_t(cu)<<(4*(ku+i));
     for(int i=0;i<removed_v;++i)b|=uint32_t(cv)<<(4*(gv+i));
     for(int i=0;i<moved;++i)a|=((b>>(4*(end-i-1)))&15u)<<(4*(k+i));
     const int stay=end-moved;
     b&=(uint32_t(1)<<(4*stay))-1;
     if((cu&&int(a>>(4*(k+moved-1)))==cu)
        ||(cv&&stay&&int(b>>(4*(stay-1)))==cv))return nullopt;
     return pair{a,b};
  }
  vector<Move> path_bridge(const Packed& root,const Packed& goal,const vector<int>& points,
                           int cap,const PatchMap& ar,const array<int8_t,V>& home,
                           Clock::time_point stop,Stats& st,int width=48,span<const Packed> earlier={},int* chosen=nullptr)const{
     constexpr int Q=24,R=13;
     assert(points.size()<=Q&&cap>=1&&cap<R);
     const int n0=points.size();
     array<int8_t,V> ids;ids.fill(-1);
     for(int i=0;i<n0;++i)ids[points[i]]=i;
     int8_t jhome[Q];
     array<array<array<int8_t,8>,4>,Q> ed;
     array<uint32_t,Q> expect{};
     struct Node{array<uint32_t,Q> board{};int score=0,md=0,from=0;Move m{};uint64_t key=0;};
     Node init;
     int8_t need[Q][13]{},piece[Q][13]{};
     constexpr int INF=90;
     for(int i=0;i<n0;++i){
        int q=points[i];jhome[i]=home[q];
        init.board[i]=root[q];expect[i]=goal[q];
        fill(piece[i],piece[i]+13,INF);
        for(unsigned x=expect[i];x;x>>=4)++need[i][x&15];
        for(int d=0;d<4;++d)for(int l=0;l<8;++l)
           ed[i][d][l]=ar[q][d][l]<0?-1:ids[ar[q][d][l]];
     }
     if(init.board==expect)return {};
     // Estimating moves to a color target is only a beam ordering score.
     // The admissible prune is the number of mismatched cells / 2.
     for(int i=0;i<n0;++i)for(int j=0;j<n0;++j){
        int q=points[i],z=points[j];
        int dv=abs(q/n-z/n)+abs(q%n-z%n);
        int d=(dv+1)/2;
        for(int c=1;c<=K;++c)if(need[j][c]||home[z]==c)piece[i][c]=min(int(piece[i][c]),d);
     }
     const auto hash=[](uint32_t data,int q){
        uint64_t x=(uint64_t(data)<<9)+q;
        x=(x^(x>>30))*0xbf58476d1ce4e5b9ull;
        x=(x^(x>>27))*0x94d049bb133111ebull;
        return x^(x>>31);
     };
     auto local_metric=[&](uint32_t w,int j){
        if(w==expect[j])return 0;
        int val=16;
        uint32_t x=w,y=expect[j];
        while(x&&y&&(x&15)==(y&15)){x>>=4;y>>=4;}
        for(uint32_t a=x;a;a>>=4)val+=3+min(15,int(piece[j][a&15]));
        return val+level(y)*3;
     };
     struct Exit {array<uint32_t,Q> board;int length,discrepancy;};
     unordered_map<uint64_t,Exit> exits;
     if(!earlier.empty()){
        assert(chosen);
        for(int j=0;j<int(earlier.size());++j){
           const auto& e=earlier[j];
           Exit z{};z.length=3+j;
           uint64_t k=0;
           for(int i=0;i<n0;++i){
              z.board[i]=e[points[i]];z.discrepancy+=z.board[i]!=expect[i];k^=hash(z.board[i],i);
           }
           exits[k]=z;
        }
     }
     int mismatch=0;
     for(int i=0;i<n0;++i){
        init.key^=hash(init.board[i],i);
        mismatch+=init.board[i]!=expect[i];
        init.score+=local_metric(init.board[i],i);
     }
     init.md=mismatch;
     vector<Node> layers[R];layers[0].push_back(init);
          struct ReverseResult {
        array<vector<Node>,4> layer;
        unordered_map<uint64_t,pair<int,int>> states;
     } backward;
     auto unpack_reverse=[&](pair<int,int> v){
        vector<Move> arr;
        while(v.first>0){
           const auto& x=backward.layer[v.first][v.second];
           arr.push_back(x.m);v={v.first-1,x.from};
        }
        return arr;
     };
     if constexpr(PATCH_MODE==3||PATCH_MODE==4||PATCH_MODE==6){
        if(cap>=4&&Clock::now()<stop){
           const int rmax=min(3,1+cap/4),rwidth=PATCH_MODE==4?64:32;
           backward.states.reserve((1+rmax)*rwidth);
           Node end;end.board=expect;
           array<int,13> max_color{};
           for(int i=0;i<n0;++i){
              end.key^=hash(end.board[i],i);
              for(uint32_t a=init.board[i];a;a>>=4)++max_color[a&15];
              end.md+=end.board[i]!=init.board[i];
           }
           backward.states[end.key]={0,0};backward.layer[0].push_back(end);
           auto metric=[&](uint32_t w,int i){
              auto u=init.board[i];
              if(w==u)return 0;
              while(w&&u&&(w&15)==(u&15)){w>>=4;u>>=4;}
              return 15+5*level(w)+4*level(u);
           };
           for(int i=0;i<n0;++i)backward.layer[0][0].score+=metric(end.board[i],i);
           vector<Node> next;next.reserve(1024);
           unordered_set<uint64_t> seen_back;seen_back.reserve(1024);
           for(int depth=0;depth<rmax&&Clock::now()<stop;++depth){
              next.clear();seen_back.clear();
              const auto& layer=backward.layer[depth];
              for(int ix=0;ix<(int)layer.size();++ix){
                 const auto& a=layer[ix];
                 auto missing=max_color;
                 for(int cell=0;cell<n0;++cell)for(uint32_t w=a.board[cell];w;w>>=4)--missing[w&15];
                 for(int i=0;i<n0;++i){
                    const int hu=level(a.board[i]),cu=jhome[i],max_u=(cu?missing[cu]:0);
                    for(int ra=0;ra<=min(7-hu,max_u);++ra){
                       const int k=hu+ra;
                       for(int d=0;d<4;++d)for(int l=0;l<=k;++l){
                          const int j=ed[i][d][l];if(j<0)continue;
                          const int hv=level(a.board[j]),cv=jhome[j],max_v=(cv?missing[cv]:0);
                          for(int rb=0;rb<=min(8-hv,max_v);++rb)for(int x=max(1,rb);x<=min(8-k,hv+rb);++x){
                             auto uv=predecessor(a.board[i],a.board[j],l+1,cu,cv,ra,rb,x);
                             if(!uv)continue;
                             const auto [u,v]=*uv;
                             int md=a.md-(a.board[i]!=init.board[i])-(a.board[j]!=init.board[j])
                                   +(u!=init.board[i])+(v!=init.board[j]);
                             if(md>2*(cap-1-depth))continue;
                             const uint64_t h0=a.key^hash(a.board[i],i)^hash(a.board[j],j)^hash(u,i)^hash(v,j);
                             if(backward.states.contains(h0)||!seen_back.insert(h0).second)continue;
                             Node b=a;b.board[i]=u;b.board[j]=v;b.from=ix;b.m={short(points[i]),uint8_t(k),uint8_t(d),uint8_t(l+1)};
                             b.score=a.score-metric(a.board[i],i)-metric(a.board[j],j)+metric(u,i)+metric(v,j);
                             b.key=h0;b.md=md;
                             next.push_back(b);++st.patch_rstates;
                          }
                       }
                    }
                 }
                 if((ix&3)==0&&Clock::now()>=stop)break;
              }
              auto less=[](const Node& a,const Node& b){return tie(a.score,a.key)<tie(b.score,b.key);};
              if(next.empty())break;
              if(int(next.size())>rwidth){
                 nth_element(next.begin(),next.begin()+rwidth,next.end(),less);next.resize(rwidth);
              }
              sort(next.begin(),next.end(),less);
              backward.layer[depth+1]=next;
              for(int j=0;j<int(next.size());++j)backward.states[next[j].key]={depth+1,j};
           }
           if(auto it=backward.states.find(init.key);it!=backward.states.end()&&
              backward.layer[it->second.first][it->second.second].board==init.board){
              ++st.patch_reverse;return unpack_reverse(it->second);
           }
        }
     }

     unordered_set<uint64_t> expanded;
     if constexpr(PATCH_MODE>=3)expanded.reserve(width*cap+4);
     unordered_set<uint64_t> seen[2];
     for(auto& t:seen)t.reserve(width*35);
     StampSet fast_seen((PATCH_SPEED&2)?width*32:0);
     vector<Node> pending;pending.reserve(width*25);
     for(int dep=0;dep<cap;++dep){
        if(Clock::now()>=stop)break;
        auto& fresh=seen[dep&1];
        if constexpr(PATCH_SPEED&2)fast_seen.clear(); else fresh.clear();
        pending.clear();
        int allowed_gap=2*(cap-1-dep);
        for(const auto& [_,z]:exits)if(z.length>dep+1)
            allowed_gap=max(allowed_gap,z.discrepancy+2*(z.length-2-dep));
        for(int j=0;j<int(layers[dep].size());++j){
           const Node& a=layers[dep][j];
           if constexpr(PATCH_MODE>=3)expanded.insert(a.key);
           int fast_cost[Q]; 
           if constexpr(PATCH_SPEED&4)
              for(int i=0;i<n0;++i)fast_cost[i]=local_metric(a.board[i],i);
           for(int i=0;i<n0;++i){
              const int h=level(a.board[i]);
              if(!h)continue;
              for(int d=0;d<4;++d)for(int l=0;l<h;++l){
                 int q=ed[i][d][l];if(q<0)continue;
                 const int g=level(a.board[q]);
                 for(int k=max(l,h+g-8);k<h;++k){
                    const auto [u,v]=flip_move(a.board[i],a.board[q],k,jhome[i],jhome[q]);
                    int gap=a.md-int(a.board[i]!=expect[i])-int(a.board[q]!=expect[q])
                              +int(u!=expect[i])+int(v!=expect[q]);
                    if(gap>allowed_gap)continue;
                    const Move m{short(points[i]),uint8_t(k),uint8_t(d),uint8_t(l+1)};
                    if(gap==0){
                        vector<Move> out{m};int ix=j;
                        for(int back=dep;back>0;--back){auto& x=layers[back][ix];out.push_back(x.m);ix=x.from;}
                        reverse(out.begin(),out.end());return out;
                    }
                    const uint64_t h0=a.key^hash(a.board[i],i)^hash(a.board[q],q)^hash(u,i)^hash(v,q);
                    if constexpr(PATCH_MODE>=5){
                       if(auto it=exits.find(h0);it!=exits.end()&&it->second.length>dep+1){
                          const auto& qt=it->second.board;
                          bool matches=true;
                          for(int j0=0;j0<n0;++j0)
                             if(qt[j0]!=(j0==i?u:j0==q?v:a.board[j0])){matches=false;break;}
                          if(matches){
                             vector<Move> out{m};int ix=j;
                             for(int back=dep;back>0;--back){auto& x=layers[back][ix];out.push_back(x.m);ix=x.from;}
                             reverse(out.begin(),out.end());*chosen=it->second.length;
                             ++st.patch_alt_exit;return out;
                          }
                       }
                    }
                    if constexpr(PATCH_MODE>=3){
                       if(auto it=backward.states.find(h0);it!=backward.states.end()&&it->second.first+dep+1<=cap){
                           const auto& qt=backward.layer[it->second.first][it->second.second].board;
                           bool matches=true;
                           for(int x=0;x<n0;++x)if(qt[x]!=(x==i?u:x==q?v:a.board[x])){matches=false;break;}
                           if(matches){
                              vector<Move> out{m};int ix=j;
                              for(int back=dep;back>0;--back){auto& x=layers[back][ix];out.push_back(x.m);ix=x.from;}
                              reverse(out.begin(),out.end());
                              auto b=unpack_reverse(it->second);out.insert(out.end(),b.begin(),b.end());
                              ++st.patch_reverse;return out;
                           }
                       }
                       if(expanded.contains(h0))continue;
                    }
                    if constexpr(PATCH_SPEED&2){if(!fast_seen.insert(h0))continue;}
                    else if(!fresh.insert(h0).second)continue;
                    const int cost=a.score-((PATCH_SPEED&4)?fast_cost[i]:local_metric(a.board[i],i))
                                          -((PATCH_SPEED&4)?fast_cost[q]:local_metric(a.board[q],q))
                                  +local_metric(u,i)+local_metric(v,q);
                    Node b=a;b.board[i]=u;b.board[q]=v;b.score=cost;b.md=gap;b.key=h0;b.m=m;b.from=j;
                    pending.push_back(b);++st.patch_states;
                 }
              }
           }
           if((j&7)==0&&Clock::now()>=stop)break;
        }
        if(pending.empty())break;
        auto less=[](const Node& a,const Node& b){return tie(a.score,a.key)<tie(b.score,b.key);};
        if(int(pending.size())>width){
           nth_element(pending.begin(),pending.begin()+width,pending.end(),less);pending.resize(width);
        }
        sort(pending.begin(),pending.end(),less);
        layers[dep+1]=pending;
     }
     return {};
  }
  vector<Move> patch_retime(vector<Move> plan,Clock::time_point stop,Stats& st,int fixed=-1,uint32_t seed=722553)const{
     if(plan.size()<3)return plan;
     const auto ar=patch_map();
     array<int8_t,V> h{};for(int c=0;c<K;++c)h[homes[c]]=c+1;
     Packed start{};for(int i=0;i<s;++i)if(g0[i]>=0)start[i]=g0[i]+1;
     mt19937 rng(seed);
     vector<Packed> states;
     vector<int> events;
     vector<Move> best_plan;
     if constexpr(PATCH_NEUTRAL)best_plan=plan;
     int last_gain=0;
     struct MergeHash {
        size_t operator()(const vector<uint32_t>& e) const {
           size_t v=32747473;
           for(auto x:e)v=(v^x)*998243399u+(v>>23);
           return v;
        }
     };
     unordered_set<vector<uint32_t>,MergeHash> failures;
     for(int it=0;Clock::now()<stop&&(fixed<0||it<fixed);++it){
        if(states.empty()){
           states.push_back(start);events.clear();
           for(int i=0;i<int(plan.size());++i){
              const Move m=plan[i];const int q=ar[m.p][m.d][m.z-1];
              auto a=states.back();
              if(a[q]||h[q]||h[m.p])events.push_back(i);
              actual_apply(a,m,ar,h);states.push_back(a);
           }
        }
        if(events.empty())break;
        if(plan.size()<4)break;
        if constexpr(PATCH_NEUTRAL){
           if(it-last_gain>56 && it%7==0){
              struct Probe {int a,b,steps;};
              const int e=int(rng()%(plan.size()-1));
              const auto &m=plan[e], &z=plan[e+1];
              if(!(tie(m.p,m.k,m.d,m.z)==tie(z.p,z.k,z.d,z.z))){
                auto x=states[e];
                auto legal=[&](Move op){
                  if(op.k>=level(x[op.p])||!op.z||op.z>op.k+1)return false;
                  int q=ar[op.p][op.d][op.z-1];
                  if(q<0||level(x[q])+level(x[op.p])-op.k>8)return false;
                  actual_apply(x,op,ar,h);return true;
                };
                if(legal(z)&&legal(m)&&x==states[e+2]){
                   swap(plan[e],plan[e+1]);++st.patch_neutral;
                   states.clear();continue;
                }
              }
           }
        }
        int e=events[rng()%events.size()];
        int size=4+rng()%8;
        size=min(size,int(plan.size()));
        int l=clamp(e-int(rng()%size),0,int(plan.size())-size), r=l+size;
        vector<int> points;array<bool,V> on{};
        auto add=[&](int p){if(p>=0&&!on[p]&&points.size()<24){points.push_back(p);on[p]=true;}};
        for(int i=l;i<r;++i){
           const auto m=plan[i];add(m.p);add(ar[m.p][m.d][m.z-1]);
        }
        if(points.size()<3)continue;
        const int fixed_n=points.size();
        // Additional locations are only temporary buffers; their original
        // ordered stacks must be restored before reusing the untouched suffix.
        if(it%3!=0)for(int j=0;j<fixed_n&&points.size()<17;++j)
           for(int d=0;d<4&&points.size()<17;++d)
              add(ar[points[j]][d][0]);
        const bool eq_eligible=PATCH_NEUTRAL==2&&it-last_gain>42&&it%5==0;
        vector<uint32_t> key;
        if constexpr(PATCH_SPEED&8){
           key.reserve(2+size+points.size()*2);
           key.push_back(2*size+eq_eligible);
           for(int i=l;i<r;++i){
              const auto m=plan[i];key.push_back(m.p+(uint32_t(m.k)<<9)+(uint32_t(m.d)<<13)+(uint32_t(m.z)<<15));
           }
           for(int p:points){key.push_back(p);key.push_back(states[l][p]);}
           if(failures.contains(key)){++st.patch_duplicate;continue;}
        }
        ++st.patch_attempts;
        int use_size=size;
        span<const Packed> others;
        if constexpr(PATCH_MODE>=5)if(size>3)others=span<const Packed>(states).subspan(l+3,size-3);
        vector<Move> a;
        if constexpr(SINGLE_BRIDGE)if(!eq_eligible){
           const auto quick=min(stop,Clock::now()+chrono::microseconds(380));
           a=solitary_bridge(states[l],states[r],size-1,ar,h,quick,st);
           if(!a.empty())st.single_saved+=size-a.size();
        }
        if(a.empty())a=path_bridge(states[l],states[r],points,size-1+eq_eligible,ar,h,stop,st,PATCH_MODE==2?96:40,others,&use_size);
        r=l+use_size;
        if(a.empty()&&states[l]!=states[r]){
           if constexpr(PATCH_SPEED&8)if(failures.size()<16000 && Clock::now()<stop)
              failures.insert(move(key));
           continue;
        }
        assert(a.size()<=unsigned(use_size));
        if(a.size()==unsigned(use_size)){
           const bool same=equal(a.begin(),a.end(),plan.begin()+l,[](Move a,Move b){
              return tie(a.p,a.k,a.d,a.z)==tie(b.p,b.k,b.d,b.z);
           });
           if(same)continue;
           ++st.patch_neutral;
        }
        auto scratch=states[l];
        for(auto m:a)actual_apply(scratch,m,ar,h);
        if(scratch!=states[r])abort();
        if(a.size()<unsigned(use_size)){++st.patch_accept;st.patch_gains+=use_size-a.size();last_gain=it;}
        plan.erase(plan.begin()+l,plan.begin()+r);plan.insert(plan.begin()+l,a.begin(),a.end());
        if constexpr(PATCH_NEUTRAL)if(plan.size()<best_plan.size())best_plan=plan;
        states.clear();
     }
     if constexpr(PATCH_NEUTRAL)return best_plan;
     return plan;
  }
  struct ShapeCost {
     const Problem& p;
     bool use_order;
     array<Sheet,12> near;
     vector<array<uint16_t,12>> tour;
     unordered_map<uint64_t,int> memo;
     ShapeCost(const Problem& z,bool ord):p(z),use_order(ord),near(z.d0),tour(ord?0:1u<<z.K) {
        memo.reserve(16384);
        if(ord)return;
        for(int mask=1;mask<(1<<p.K);++mask)for(int c=0;c<p.K;++c){
           int d=30000;
           for(unsigned k=mask;k;k&=k-1){
              int j=countr_zero(k);
              d=min(d,int(tour[mask^(1<<j)][j])+int(near[j][p.homes[c]]));
           }
           tour[mask][c]=d;
        }
     }
     pair<int,uint32_t> first(uint32_t w)const {
        int c=w&15;while(int(w&15)==c)w>>=4;
        return {c-1,w};
     }
     pair<int,uint32_t> last(uint32_t w)const {
        int d=4*(level(w)-1),c=w>>d;
        while(d>=0&&int(w>>d)==c){
           w&=(uint32_t(1)<<d)-1;d-=4;
        }
        return {c-1,w};
     }
     int goal(uint32_t w,int at){
        if(!w)return 0;
        const unsigned h=level(w);
        const uint32_t other=reversed_stack(w,h);
        const uint64_t key=uint64_t(min(w,other))|(uint64_t(at)<<32);
        if(auto it=memo.find(key);it!=memo.end())return it->second;
        int best=30000;
        if(!use_order){
           unsigned mask=0;for(uint32_t x=w;x;x>>=4)mask|=1u<<((x&15)-1);
           for(unsigned k=mask;k;k&=k-1){
              int j=countr_zero(k);
              best=min(best,int(near[j][at])+int(tour[mask^(1u<<j)][j]));
           }
        }else{
           const auto [a,x]=first(w);
           const auto [b,y]=last(w);
           best=min(int(near[a][at])+goal(x,p.homes[a]),int(near[b][at])+goal(y,p.homes[b]));
        }
        if(memo.size()<140000)memo.emplace(key,best);
        return best;
     }
  };
  vector<Move> finish_packets(const Packed& board,const vector<int>& starts,const PatchMap& ar,
                              const array<int8_t,V>& home,Clock::time_point deadline)const{
     vector<Move> best;
     int best_value=0,attempts=0;
     for(int src:starts){
        const int height=level(board[src]);
        for(int k:{0,height-1}){
           if(k!=0&&height==1)continue;
           if(k==0&&height==1&&best_value>0&&attempts>20)continue;
           const uint32_t cargo=board[src]>>(4*k);
           const int cap=height-k;
           const uint32_t words[2]={cargo,reversed_stack(cargo,cap)};
           const int goalc[2]={int(words[0]>>(4*(cap-1)))-1,int(words[1]>>(4*(cap-1)))-1};
           int matched[2]={};
           for(int t=0;t<2;++t)for(int j=cap-1;j>=0&&int((words[t]>>(4*j))&15)==goalc[t]+1;--j)++matched[t];
           int destinations[2]={homes[goalc[0]],homes[goalc[1]]};
           if(level(board[destinations[0]])+cap>8&&level(board[destinations[1]])+cap>8)continue;
           ++attempts;
           array<int16_t,2*V> dist,pre;
           array<uint8_t,2*V> direction,length;
           dist.fill(-1);
           short q[2*V]; q[0]=2*src;dist[q[0]]=0;
           int last=1,reach=0;
           for(int i=0;i<last;++i){
              const int code=q[i],p=code/2,step=dist[code],parity=code&1;
              if(step&&p==destinations[parity]){
                 // Exact retained count; all other vertices are just supports.
                 const int v=(1024*matched[parity]+32*cap)/(step+1);
                 if(v>best_value){
                    best_value=v;best.clear();
                    for(int a=code;a!=2*src;a=pre[a]){
                       int b=pre[a]/2;
                       best.push_back({short(b),uint8_t(b==src?k:level(board[b])),direction[a],length[a]});
                    }
                    reverse(best.begin(),best.end());
                 }
                 if(++reach==2)break;
                 continue;
              }
              if(step&&best_value>0&&1024*max(matched[0],matched[1])+32*cap<=best_value*(step+1))break;
              int max_jump=1+(p==src?k:level(board[p]));
              for(int d=0;d<4;++d)for(int z=0;z<max_jump;++z){
                 int v=ar[p][d][z];if(v<0)break;
                 if(v==src||level(board[v])+cap>8)continue;
                 const int at=2*v+(parity^1);if(dist[at]>=0)continue;
                 dist[at]=step+1;pre[at]=code;direction[at]=d;length[at]=z+1;q[last++]=at;
              }
           }
        }
        if((attempts>=22&&best_value>0)||Clock::now()>=deadline)break;
     }
     return best;
  }

  vector<Move> forest_construct(Clock::time_point end,Stats& st,int kind,uint32_t seed)const{
     const auto ar=patch_map();
     array<int8_t,V> home{};for(int c=0;c<K;++c)home[homes[c]]=c+1;
     Packed board{};for(int p=0;p<s;++p)if(g0[p]>=0)board[p]=g0[p]+1;
     ShapeCost f(*this,kind%2==0);
     array<int,V> load{},version{};
     for(int p=0;p<s;++p)load[p]=f.goal(board[p],p);
     int alive=people;
     mt19937 rng(seed);
     struct Act {
         int priority=0,old_u=0,old_v=0;
         Move m{};
         bool operator<(const Act& a)const{return priority<a.priority;}
     };
     priority_queue<Act> pq;
     auto publish=[&](int p,int d,int l,int first){
         int q=ar[p][d][l];
         int h=level(board[p]);
         if(q<0||h<l+1)return;
         int g=level(board[q]);
         for(int k=max(l,h+g-8);k<h;++k){
            auto [u,v]=flip_move(board[p],board[q],k,home[p],home[q]);
            int delta=load[p]+load[q]-f.goal(u,p)-f.goal(v,q);
            if(delta<=0)continue;
            const int red=h+g-level(u)-level(v);
            int merge=int(u==0&&v&&g>0);
            const int priority=128*delta+48*red+64*merge+int(rng()%64);
            pq.push({priority,version[p],version[q],{short(p),uint8_t(k),uint8_t(d),uint8_t(l+1)}});
         }
     };
     auto pub=[&](int p,bool incoming){
         for(int d=0;d<4;++d)for(int l=0;l<8;++l){
            if(ar[p][d][l]<0)break;
            if(l<level(board[p]))publish(p,d,l,0);
            if(incoming)publish(ar[p][d][l],d^1,l,0);
         }
     };
     for(int p=0;p<s;++p)if(board[p])pub(p,false);
     vector<Move> path;
     for(int work=0;!pq.empty()&&alive>0&&(work&31?true:Clock::now()<end);++work){
        const Act best=pq.top();pq.pop();
        const auto m=best.m;
        int u=m.p,v=ar[u][m.d][m.z-1];
        if(best.old_u!=version[u]||best.old_v!=version[v])continue;
        const int before=level(board[u])+level(board[v]);
        actual_apply(board,m,ar,home);path.push_back(m);
        alive-=before-level(board[u])-level(board[v]);
        ++version[u];++version[v];load[u]=f.goal(board[u],u);load[v]=f.goal(board[v],v);
        pub(u,true);pub(v,true);
        if(pq.size()>500000)break;
     }
     st.forest_prefix+=path.size();st.forest_left+=alive;
     int evacuate=0;
     // Exact legality, only the top from one stack is moving. Traversing a
     // temporary stack preserves all slime underneath except official home pops.
     while(alive&&Clock::now()<end){
        array<int,V> queue;vector<int> starts;
        for(int p=0;p<s;++p)if(board[p]){
            const int c=(board[p]>>(4*(level(board[p])-1)))-1;
            starts.push_back(p);
        }
        sort(starts.begin(),starts.end(),[&](int a,int b){
           int c=(board[a]>>(4*(level(board[a])-1)))-1;
           int d=(board[b]>>(4*(level(board[b])-1)))-1;
           return pair{d0[c][a],-level(board[a])}<pair{d0[d][b],-level(board[b])};
        });
        bool progress=false;
        if(kind>=3){
           auto seq=finish_packets(board,starts,ar,home,end);
           if(!seq.empty()){
              const int old=alive;
              for(auto m:seq){
                 const int s0=m.p,t0=ar[m.p][m.d][m.z-1];
                 const int p=level(board[s0])+level(board[t0]);
                 actual_apply(board,m,ar,home);path.push_back(m);
                 alive-=p-level(board[s0])-level(board[t0]);
              }
              assert(alive<old);
              continue;
           }
        }
        for(int u:starts){
           if(Clock::now()>=end)break;
           const int c=(board[u]>>(4*(level(board[u])-1)))-1,h=homes[c];
           if(level(board[h])>=8)continue;
           Sheet pre;pre.fill(-1);pre[u]=u;
           array<uint8_t,V> direction,length;
           queue[0]=u;int last=1;
           for(int i=0;i<last&&pre[h]<0;++i){
              const int v=queue[i],zmax=level(board[v])+int(v!=u);
              for(int d=0;d<4;++d)for(int l=0;l<zmax;++l){
                 int q=ar[v][d][l];if(q<0)break;
                 if(pre[q]>=0||level(board[q])>=8)continue;
                 pre[q]=v;direction[q]=d;length[q]=l+1;queue[last++]=q;
              }
           }
           if(pre[h]<0)continue;
           vector<Move> seq;
           for(int a=h;a!=u;a=pre[a]){
              const int b=pre[a];
              seq.push_back({short(b),uint8_t(level(board[b])-int(b==u)),direction[a],length[a]});
           }
           for(int j=int(seq.size())-1;j>=0;--j){
              auto m=seq[j];const int s0=m.p,t0=ar[m.p][m.d][m.z-1];
              const int p=level(board[s0])+level(board[t0]);
              actual_apply(board,m,ar,home);path.push_back(m);
              alive-=p-level(board[s0])-level(board[t0]);
           }
           progress=true;break;
        }
        if(!progress){
           if(++evacuate>=10)break;
           for(int u:starts)if(level(board[u])==8&&!progress)for(int d=0;d<4&&!progress;++d){
               int v=ar[u][d][0];if(v<0||level(board[v])==8)continue;
               Move m{short(u),7,uint8_t(d),1};int v0=level(board[u])+level(board[v]);
               actual_apply(board,m,ar,home);path.push_back(m);
               alive-=v0-level(board[u])-level(board[v]);progress=true;
           }
           if(!progress)break;
        }
     }
     if(alive)return {};
     ++st.forest_solved;st.forest_best=min(st.forest_best,int(path.size()));
     return path;
  }
  // A packet is a converging tree, not necessarily a single pickup chain.
  // The subset DP is exact on frozen external footprints. Our reconstruction
  // may touch other branches early, so the full physical boundary is priced.
  vector<Move> tree_packet(const Route& nodes,const Sheet& before,int bound,Clock::time_point end,
                           Stats& st)const{
     const int m=nodes.size();if(m<3||m>8||bound<=m||Clock::now()>=end)return {};
     const int all=(1<<m)-1,h=homes[before[nodes[0]]],color=before[nodes[0]];
     const int inf=bound;
     if(bound>=2000)return {};
     auto base=before;for(int q:nodes)base[q]=-1;
     vector<short> dp((all+1)*s,inf),choice((all+1)*s);
     for(int i=0;i<m;++i)dp[(1<<i)*s+nodes[i]]=0;
     struct Ticket{short p;int next;};
     vector<Ticket> entries;entries.reserve(s*8);
     vector<int> queue(bound);
     for(int mask=1;mask<=all;++mask){
        if((mask&3)==0&&Clock::now()>=end)return {};
        auto* dist=dp.data()+mask*s;
        auto* pred=choice.data()+mask*s;
        const int cargo=popcount(unsigned(mask)),anchor=mask&-mask,t=mask^anchor;
        if(t)for(int sub=(t-1)&t;;sub=(sub-1)&t){
           // Non-empty complement and each unordered split once.
           const int a=sub|anchor,b=mask^a;
           for(int p=0;p<s;++p){
              if(cargo==8&&base[p]>=0)continue;
              const int q=dp[a*s+p]+dp[b*s+p];
              if(q<dist[p]){dist[p]=q;pred[p]=a;}
           }
           if(!sub)break;
        }
        fill(queue.begin(),queue.end(),-1);entries.clear();
        auto push=[&](int d,int p){
           const int old=queue[d];queue[d]=entries.size();entries.push_back({short(p),old});
        };
        for(int p=0;p<s;++p)if(dist[p]<inf)push(dist[p],p);
        for(int d=0;d+1<inf;++d)while(queue[d]>=0){
           int at=queue[d],p=entries[at].p;queue[d]=entries[at].next;
           if(dist[p]!=d||p==h)continue;
           const int stride=1+(base[p]>=0);
           for(int v=0;v<4;++v)for(int z=0;z<stride;++z){
              const int q=ray[p][v][z];
              if(q<0||(cargo==8&&base[q]>=0)||dist[q]<=d+1)continue;
              dist[q]=d+1;pred[q]=-p-1;push(d+1,q);
           }
        }
     }
     if(dp[all*s+h]>=bound)return {};
     ++st.tree_relaxed;
     Sheet after=before;for(int q:nodes)after[q]=-1;
     const auto ar=patch_map();
     array<int8_t,V> known{};for(int c=0;c<K;++c)known[homes[c]]=c+1;
     for(int reverse0=0;reverse0<2;++reverse0){
        Packed board{};for(int q=0;q<s;++q)if(before[q]>=0)board[q]=before[q]+1;
        vector<Move> out;
        auto schedule=[&](auto&& go,int mask,int at)->bool{
           const int parent=choice[mask*s+at];
           if(!parent)return level(board[at])>0&&(board[at]&15)==unsigned(color+1);
           if(parent>0){
              const int a=parent,b=mask^parent;
              return reverse0?go(go,b,at)&&go(go,a,at):go(go,a,at)&&go(go,b,at);
           }
           const int p=-parent-1;
           if(!go(go,mask,p))return false;
           const int count=popcount(unsigned(mask)),height=level(board[p]);
           if(height<count||level(board[at])+count>8)return false;
           const int k=height-count;
           for(uint32_t t=board[p]>>(4*k);t;t>>=4)if((t&15)!=unsigned(color+1))return false;
           for(int d=0;d<4;++d)for(int z=0;z<min(2,k+1);++z)if(ar[p][d][z]==at){
              const Move x{short(p),uint8_t(k),uint8_t(d),uint8_t(z+1)};
              actual_apply(board,x,ar,known);out.push_back(x);return true;
           }
           return false;
        };
        if(schedule(schedule,all,h)&&int(out.size())<bound && boundary_ok(before,after,out)){
           ++st.tree_legal;return out;
        }
     }
     return {};
  }
  vector<Move> tree_sweep(const vector<Move>& solution,Clock::time_point end,Stats& st,int max_m)const{
     vector<Packet> a=dissect(solution);
     vector<Sheet> before{g0};
     vector<int> index;
     for(int i=0;i<int(a.size());++i){
        auto g=before.back();
        for(int p:a[i].nodes)g[p]=-1;
        before.push_back(g);
        if(a[i].nodes.size()>=3&&int(a[i].nodes.size())<=max_m)index.push_back(i);
     }
     sort(index.begin(),index.end(),[&](int i,int j){
        const auto rank=[&](int i){
           const auto& u=a[i].nodes;
           // Favor scattered packets rather than pouring budget into mostly
           // one-jump chains which are already close to the pickup lower bound.
           return int(40*(a[i].moves.size()-u.size())/(2+u.size()));
        };
        return pair{rank(i),i}>pair{rank(j),j};
     });
     for(int i:index){
        if(Clock::now()>=end)break;
        const int m=a[i].nodes.size(),old=a[i].moves.size();
        const auto cap=min(end,Clock::now()+chrono::microseconds(m<=5?3600:m==6?7800:12000));
        ++st.tree_trials;
        auto x=tree_packet(a[i].nodes,before[i],old,cap,st);
        if(!x.empty()){st.tree_gain+=old-x.size();a[i].moves=move(x);}
     }
     vector<Move> out;
     for(const auto& q:a)out.insert(out.end(),q.moves.begin(),q.moves.end());
     return out;
  }
  // Exact shortest in the subspace with one moving stack. Every other stack
  // is stationary; it may be borrowed as support, but never picked up.
  // Home returns can only delete end-runs of the original word, so at most
  // O(height²) distinct words (up to reversal) can be encountered per cell.
  vector<Move> solitary_bridge(const Packed& root,const Packed& target,int cap,
                               const PatchMap& ar,const array<int8_t,V>& home,
                               Clock::time_point end,Stats& st)const{
     array<int,2> diff{};int m=0;
     for(int p=0;p<s;++p)if(root[p]!=target[p]){
        if(m==2)return {};diff[m++]=p;
     }
     if(m==0)return {};
     vector<Move> best;
     for(int j=0;j<m;++j){
        int source=diff[j],dest=m==1?-1:diff[1-j];
        const int len=level(root[source]);
        for(int k=0;k<len;++k){
           if(Clock::now()>=end)break;
           if(unwrap(root[source]&((1u<<(4*k))-1),home[source])!=target[source])continue;
           Packed ground=root;ground[source]=target[source];
           const uint32_t carried=root[source]>>(4*k);
           if(dest>=0&&level(target[dest])<level(ground[dest]))continue;
           struct Node{int p,step,prev;uint32_t word;Move m;};
           vector<Node> q;q.reserve(256);q.push_back({source,0,-1,carried,{}});
           StampSet seen(256);
           // The original source's k may include an exposed home run that
           // will disappear on the first action. Do not mark it as visited.
           ++st.single_trials;
           bool found=false;
           for(int i=0;i<int(q.size());++i){
              const auto a=q[i];const int n=level(a.word);
              if(a.step>=cap)break;
              if((i&63)==0&&Clock::now()>=end)break;
              const int maxk=i==0?k:level(ground[a.p]);
              int expose=0;
              if(i&&home[a.p])for(uint32_t x=a.word;x&&int(x&15)==home[a.p];x>>=4)++expose;
              for(int leave=0;leave<=min(expose,n-1)&&!found;++leave){
                 const int k2=maxk+leave;
                 const uint32_t active=reversed_stack(a.word>>(4*leave),n-leave);
                 for(int d=0;d<4&&!found;++d)for(int z=0;z<=k2&&!found;++z){
                    int p=ar[a.p][d][z];if(p<0)break;
                    const int u=level(ground[p]);if(u+n-leave>8)continue;
                    const uint32_t after=unwrap(active,home[p]);
                    const Move op{short(a.p),uint8_t(k2),uint8_t(d),uint8_t(z+1)};
                    bool okay=dest<0?!after:dest==p&&((ground[p]|(after<<(4*u)))==target[p]);
                    if(okay){
                       vector<Move> z0{op};
                       for(int a0=i;a0>0;a0=q[a0].prev)z0.push_back(q[a0].m);
                       reverse(z0.begin(),z0.end());
                       assert(int(z0.size())==a.step+1);
                       best=move(z0);cap=best.size()-1;found=true;break;
                    }
                    if(!after||a.step+1>=cap)continue;
                    uint64_t key=uint64_t(after)<<9|p;
                    // StampSet uses low bits; use statically mixed keys to
                    // avoid clustering the many orientations at one cell.
                    key=(key^(key>>30))*0xbf58476d1ce4e5b9ull;
                    key=(key^(key>>27))*0x94d049bb133111ebull;key^=key>>31;
                    if(seen.insert(key))q.push_back({p,a.step+1,i,after,op});
                 }
              }
           }
        }
     }
     if(!best.empty()){++st.single_accept;}
     return best;
  }
  vector<Move> stitch(span<const vector<Move>> traces,Stats& st)const{
     struct Edge {int to;Move m;};
     struct Check {Packed stack;vector<Edge> arcs;};
     const auto ar=patch_map();
     array<int8_t,V> h{};for(int c=0;c<K;++c)h[homes[c]]=c+1;
     Packed first{},empty{};
     for(int i=0;i<s;++i)if(g0[i]>=0)first[i]=g0[i]+1;
     auto hash=[](int u,uint32_t x){
        uint64_t t=uint64_t(x)<<9|u;
        t=(t^(t>>30))*0xbf58476d1ce4e5b9ull;t=(t^(t>>27))*0x94d049bb133111ebull;
        return t^(t>>31);
     };
     vector<Check> a;
     size_t cap=2;for(const auto& x:traces)cap+=x.size();
     a.reserve(cap);
     unordered_map<uint64_t,vector<int>> v;v.reserve(cap);
     auto add=[&](uint64_t k,const Packed& x){
        auto& z=v[k];
        for(int id:z)if(a[id].stack==x){++st.join_shared;return id;}
        const int id=a.size();z.push_back(id);a.push_back({x,{}});return id;
     };
     uint64_t s1=0,s2=0;
     for(int p=0;p<s;++p){s1^=hash(p,first[p]);s2^=hash(p,empty[p]);}
     const int source=add(s1,first),goal=add(s2,empty);
     int best0=INT_MAX;
     for(const auto& t:traces){
        if(t.empty())continue;
        int now=source;uint64_t z=s1;auto board=first;
        for(auto m:t){
           int i=m.p,j=ar[i][m.d][m.z-1];
           z^=hash(i,board[i])^hash(j,board[j]);
           actual_apply(board,m,ar,h);
           z^=hash(i,board[i])^hash(j,board[j]);
           const int next=add(z,board);
           a[now].arcs.push_back({next,m});
           now=next;
        }
        assert(now==goal&&board==empty);
        best0=min(best0,int(t.size()));
     }
     if(best0==INT_MAX)return {};
     st.join_nodes+=a.size();
     vector<int> visit(a.size(),-1);
     vector<Move> prev(a.size());
     vector<int> q{source};q.reserve(a.size());visit[source]=source;
     for(int i=0;i<int(q.size())&&visit[goal]<0;++i){
        int u=q[i];
        for(const auto& x:a[u].arcs)if(visit[x.to]<0){
           visit[x.to]=u;prev[x.to]=x.m;q.push_back(x.to);
        }
     }
     assert(visit[goal]>=0);
     vector<Move> out;
     for(int p=goal;p!=source;p=visit[p])out.push_back(prev[p]);
     reverse(out.begin(),out.end());
     assert(int(out.size())<=best0);
     st.join_gain+=best0-out.size();
     return out;
  }
  vector<Move> branch_patch(const vector<Move>& root,Clock::time_point e,Stats& st)const{
     const auto t=Clock::now();
     const auto d0=t+(e-t)*43/100,d1=t+(e-t)*79/100;
     vector<Move> a=patch_retime(root,d0,st,-1,722553);
     vector<Move> b=patch_retime(root,d1,st,-1,900641);
     const vector<Move> left[2]={move(a),move(b)};
     auto best=stitch(left,st);
     if(Clock::now()<e){
       auto alt=patch_retime(best,e,st,-1,1043112);
       if(alt.size()<best.size())best=move(alt);
     }
     return best;
  }

};
}

#ifndef AHC072_UNIT_TEST
int main(){
  const auto start=Clock::now(),stop=start+chrono::milliseconds(BUDGET_MS);
  ios::sync_with_stdio(false);cin.tie(nullptr);
  Problem p;p.read();Stats st;
  auto front=[&](Clock::time_point end,uint32_t seed) {
     auto plan=p.greedy_itinerary(end);
     const auto t=Clock::now(),mid=t+(end-t)*6/10;
     if(t<end)plan=p.coordinated(mid,7,st,move(plan),seed);
     if(Clock::now()<end)plan=p.retime(move(plan),end,st,seed);
     return plan;
  };
  constexpr int front_ms=(PATCH_MODE||FRONT_REPEAT||CONSTRUCT)?BUDGET_MS*PATCH_FRONT_PCT/100:BUDGET_MS;
  const auto end_front=start+chrono::milliseconds(front_ms);
  auto first=front(start+chrono::milliseconds(front_ms*38/100),0);
  auto second=front(start+chrono::milliseconds(front_ms*61/100),8301);
  if(second.size()<first.size())first.swap(second);
  const int frozen=first.size(),alternate=second.size();
  st.phase_start=frozen;
  auto best=first;
  const auto mid=start+chrono::milliseconds(front_ms*76/100);
  auto a=p.retime(first,mid,st,11241);
  const auto tree_base=TREE_MODE?a:vector<Move>{};
  if(a.size()<best.size())best=a;
  if constexpr(MIX_KIND==0){
     const auto more=start+chrono::milliseconds(front_ms*92/100);
     auto x=p.retime(move(a),more,st,19401);
     if(x.size()<best.size())best=move(x);
     if constexpr(MIX_FRESH_CONTROL){
       auto y=front(stop,40924);if(y.size()<best.size())best=move(y);
     }else{
       auto y=p.retime(move(second),stop,st,40924);if(y.size()<best.size())best=move(y);
     }
  }else{
     if constexpr(SCHEDULE_MODE){
       auto on=p.support_timetable(a,start+chrono::milliseconds(front_ms*89/100),st,7122071);
       if(on.size()<a.size())a=move(on);
       if(a.size()<best.size())best=a;
    }
    auto x=p.mixed_retime(a,start+chrono::milliseconds(front_ms*94/100),st,6251874);
     if(x.size()<best.size())best=move(x);
     auto y=p.mixed_retime(second,end_front,st,65731);
     if(y.size()<best.size())best=move(y);
     if(Clock::now()<end_front){
       auto z=p.retime(move(a),end_front,st,40924);
       if(z.size()<best.size())best=move(z);
     }
  }
  if constexpr(TREE_MODE){
     const auto t=Clock::now();
     const auto mid=t+(stop-t)*18/100;
     auto q=p.tree_sweep(tree_base,mid,st,TREE_MODE==1?6:8);
     if(q.size()<best.size())best=move(q);
  }
  if constexpr(CONSTRUCT){
     int retry=0;
     const auto deadline=PATCH_MODE?min(stop,Clock::now()+chrono::milliseconds(p.people<52?26:0)):stop;
     while(Clock::now()<deadline&&retry<8){
       auto x=p.forest_construct(deadline,st,CONSTRUCT,9927807+retry++);
       if(!x.empty()&&x.size()<best.size())best=move(x);
     }
  }
  if constexpr(BRANCH_PATCH) best=p.branch_patch(best,stop,st);
  else if constexpr(PATCH_MODE) best=p.patch_retime(move(best),stop,st);
  else if constexpr(FRONT_REPEAT) {
     if(Clock::now()<stop){
       const auto until=Clock::now()+(stop-Clock::now())/2;
       auto alt=front(until,24315);
       if(alt.size()<best.size())best=alt;
       auto mix=p.mixed_retime(alt,stop,st,55094);
       if(mix.size()<best.size())best=move(mix);
       if(Clock::now()<stop){
          auto another=p.retime(move(alt),stop,st,71151);
          if(another.size()<best.size())best=move(another);
       }
     }
  }
  cerr<<"frozen="<<frozen<<" second="<<alternate<<" moves="<<best.size()<<" greedy="<<st.greedy
      <<" phase_start="<<st.phase_start<<" post_trials="<<st.post_trials<<" post_keep="<<st.post_keep
      <<" post_gain="<<st.post_gain<<" post_fail="<<st.post_fail
      <<" mix_windows="<<st.mix_windows<<" mix_trials="<<st.mix_trials<<" mix_complete="<<st.mix_complete
      <<" exact_mix="<<st.exact_mix<<" exact_mix_keep="<<st.exact_mix_keep<<" part_trials="<<st.part_trials<<" part_accept="<<st.part_accept<<" mix_accept="<<st.mix_accept<<" mix_split="<<st.mix_split<<" mix_gain="<<st.mix_gain
      <<" tree_trials="<<st.tree_trials<<" tree_relaxed="<<st.tree_relaxed<<" tree_legal="<<st.tree_legal<<" tree_gain="<<st.tree_gain
      <<" single_trials="<<st.single_trials<<" single_accept="<<st.single_accept<<" single_saved="<<st.single_saved
      <<" join_nodes="<<st.join_nodes<<" join_shared="<<st.join_shared<<" join_gain="<<st.join_gain
      <<" forest_solved="<<st.forest_solved<<" forest_best="<<st.forest_best<<" forest_prefix="<<st.forest_prefix<<" forest_left="<<st.forest_left
      <<" cargo_trials="<<st.cargo_trials<<" cargo_kept="<<st.cargo_kept<<" cargo_gain="<<st.cargo_gain<<" cargo_states="<<st.cargo_states
      <<" bfs_hit="<<st.bfs_hit<<" bfs_miss="<<st.bfs_miss
      <<" stage_trials="<<st.stage_trials<<" stage_accept="<<st.stage_accept<<" stage_gain="<<st.stage_gain
      <<" stage_completions="<<st.stage_completions<<" patch_attempts="<<st.patch_attempts<<" patch_states="<<st.patch_states<<" patch_rstates="<<st.patch_rstates<<" patch_reverse="<<st.patch_reverse<<" patch_alt_exit="<<st.patch_alt_exit<<" patch_duplicate="<<st.patch_duplicate<<" patch_neutral="<<st.patch_neutral
      <<" schedule_trials="<<st.schedule_trials<<" schedule_rebuild="<<st.schedule_rebuild<<" schedule_accept="<<st.schedule_accept
      <<" schedule_gain="<<st.schedule_gain<<" schedule_maxspan="<<st.schedule_maxspan
      <<" patch_accept="<<st.patch_accept<<" patch_gains="<<st.patch_gains
      <<" usec="<<chrono::duration_cast<chrono::microseconds>(Clock::now()-start).count()<<'\n';
  for(auto m:best)cout<<m.p/p.n<<' '<<m.p%p.n<<' '<<int(m.k)<<' '<<dirs[m.d]<<' '<<int(m.z)<<'\n';
  return 0;
}

#endif
