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
#define BUDGET_MS 760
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
  struct MixedResult{vector<Move> ops;int split=-1;};
  MixedResult mixed_order(const Route& route,const Sheet& ground,int ca,int cb,bool allow_split,
                          Clock::time_point stop,bool shortcut=MIX_FAST)const{
    if(route.empty()||route.size()>8)return {};
    const int ha=homes[ca],hb=homes[cb];
    int n=1,at=route.front(),cnt[2]={};++cnt[ground[at]==cb];
    auto g=ground;g[at]=-1;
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
       const auto reach=parity_search(at,u,ha,hb,n,g,required);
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
       ++cnt[k];++n;at=u;g[u]=-1;
    }
    if(!cnt[0]||!cnt[1])return {};
    const auto a=home_back(ha,g),b=home_back(hb,g);
    const auto r=parity_search(at,-1,ha,hb,n,g);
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
                                 Clock::time_point stop)const{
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
       auto x=mixed_order(route,ground,ca,cb,true,stop);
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

  struct Window {vector<Unit> put;int gain=0,split=0,partial=0;};
  Window price_window(const Sheet& before,const vector<Unit>& a,int lo,int hi,int mode,Clock::time_point end,Stats& st,bool shortcut=MIX_FAST)const{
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
              auto r=dp?exact_pickup_order(all,start,ca,cb,old-remainder-best.gain,end)
                        :mixed_order(ord,start,ca,cb,mode>=2,end,shortcut);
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
         if(c==d||(MIX_KIND!=3&&a[i].nodes.size()+a[j].nodes.size()>8))continue;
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

};
}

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
  auto first=front(start+chrono::milliseconds(BUDGET_MS*38/100),0);
  auto second=front(start+chrono::milliseconds(BUDGET_MS*61/100),8301);
  if(second.size()<first.size())first.swap(second);
  const int frozen=first.size(),alternate=second.size();
  st.phase_start=frozen;
  auto best=first;
  const auto mid=start+chrono::milliseconds(BUDGET_MS*76/100);
  auto a=p.retime(first,mid,st,11241);
  if(a.size()<best.size())best=a;
  if constexpr(MIX_KIND==0){
     const auto more=start+chrono::milliseconds(BUDGET_MS*92/100);
     auto x=p.retime(move(a),more,st,19401);
     if(x.size()<best.size())best=move(x);
     if constexpr(MIX_FRESH_CONTROL){
       auto y=front(stop,40924);if(y.size()<best.size())best=move(y);
     }else{
       auto y=p.retime(move(second),stop,st,40924);if(y.size()<best.size())best=move(y);
     }
  }else{
     auto x=p.mixed_retime(a,start+chrono::milliseconds(BUDGET_MS*94/100),st,6251874);
     if(x.size()<best.size())best=move(x);
     auto y=p.mixed_retime(second,stop,st,65731);
     if(y.size()<best.size())best=move(y);
     if(Clock::now()<stop){
       auto z=p.retime(move(a),stop,st,40924);
       if(z.size()<best.size())best=move(z);
     }
  }
  cerr<<"frozen="<<frozen<<" second="<<alternate<<" moves="<<best.size()<<" greedy="<<st.greedy
      <<" phase_start="<<st.phase_start<<" post_trials="<<st.post_trials<<" post_keep="<<st.post_keep
      <<" post_gain="<<st.post_gain<<" post_fail="<<st.post_fail
      <<" mix_windows="<<st.mix_windows<<" mix_trials="<<st.mix_trials<<" mix_complete="<<st.mix_complete
      <<" exact_mix="<<st.exact_mix<<" exact_mix_keep="<<st.exact_mix_keep<<" part_trials="<<st.part_trials<<" part_accept="<<st.part_accept<<" mix_accept="<<st.mix_accept<<" mix_split="<<st.mix_split<<" mix_gain="<<st.mix_gain
      <<" usec="<<chrono::duration_cast<chrono::microseconds>(Clock::now()-start).count()<<'\n';
  for(auto m:best)cout<<m.p/p.n<<' '<<m.p%p.n<<' '<<int(m.k)<<' '<<dirs[m.d]<<' '<<int(m.z)<<'\n';
  return 0;
}
