#pragma GCC optimize("O3")
#include <bits/stdc++.h>
using namespace std;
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
#define BUDGET_MS 320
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
  vector<Move> coordinated(Clock::time_point deadline,int mode,Stats& st,vector<Move> best)const{
    Ledger book(*this,deadline,st,mode);
    mt19937 rng(4242072);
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
  vector<Move> retime(vector<Move> best,Clock::time_point end,Stats& st)const{
    auto packets=dissect(best);
    int steady=best.size();
    mt19937 rng(909072);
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


};
}
int main(){
  const auto start=Clock::now(),deadline=start+chrono::milliseconds(BUDGET_MS);
  ios::sync_with_stdio(false);cin.tie(nullptr);
  Problem p;p.read();
  auto best=p.greedy_itinerary(deadline);
  const int frozen=best.size();
  Stats st;
  const auto end_phase=POST_MODE?deadline-chrono::milliseconds(BUDGET_MS*POST_SHARE/100):deadline;
  if constexpr(MODE>=7)best=p.coordinated(end_phase,MODE,st,move(best));
  else for(int t=0;FIXED_TRIALS?t<FIXED_TRIALS:Clock::now()<deadline;++t){
    vector<Move> a;
    const bool group=MODE!=0&&(t==0||t%3!=2);
    if(group){
      a=p.block_itinerary(deadline,t,MODE,st);
      if(a.empty())break;
      ++st.trials;
    }else{
      a=p.greedy_itinerary(deadline,t+1);
      if(a.empty())break;
      ++st.greedy;
    }
    if(a.size()<best.size()){best=move(a);if(group)++st.win_p;else ++st.win_g;}
  }
  st.phase_start=best.size();
  if constexpr(POST_MODE)best=p.retime(move(best),deadline,st);
  cerr<<"frozen="<<frozen<<" moves="<<best.size()<<" greedy="<<st.greedy<<" blocks="<<st.blocks
      <<" route_trials="<<st.trials<<" metric="<<st.metric<<" partitions="<<st.partition
      <<" strict="<<st.strict<<" split="<<st.split<<" exact="<<st.exact
      <<" stable="<<st.certified<<" optimistic="<<st.optimistic
      <<" g_improve="<<st.win_g<<" p_improve="<<st.win_p<<" max_group="<<st.max_group
      <<" fixed_delta="<<st.fixed_margin<<" local_gain="<<st.full_local_gain<<" live="<<st.live_exact
      <<" cache_hit="<<st.cache_hit<<" cache_write="<<st.cache_write
      <<" order_try="<<st.order_tries<<" order_done="<<st.order_done<<" order_states="<<st.cache_visits
      <<" phase_start="<<st.phase_start<<" post_trials="<<st.post_trials
      <<" post_keep="<<st.post_keep<<" post_gain="<<st.post_gain<<" post_fail="<<st.post_fail
      <<" usec="<<chrono::duration_cast<chrono::microseconds>(Clock::now()-start).count()<<'\n';
  for(auto m:best)cout<<m.p/p.n<<' '<<m.p%p.n<<' '<<int(m.k)<<' '<<dirs[m.d]<<' '<<int(m.z)<<'\n';
}

