#define AHC056_TRACE 1
#define ROAD56_MODE 2
#define ROAD56_CACHE 1
#ifndef PROBE_MODE
#define PROBE_MODE 3
#endif
#ifndef PROBE_DEPTH
#define PROBE_DEPTH 5
#endif
#ifndef PROBE_NODES
#define PROBE_NODES 28
#endif
#ifndef PROBE_FAN
#define PROBE_FAN 8
#endif
#ifndef PROBE_TIE
#define PROBE_TIE 3
#endif
#ifndef WILD_STYLE
#define WILD_STYLE 2
#endif
#ifndef WILD_FAST
#define WILD_FAST 1
#endif
#ifndef WILD_MS
#define WILD_MS 255
#endif
#ifndef WILD_FIXED
#define WILD_FIXED 0
#endif
#ifndef WILD_ROUTE_CONTROL
#define WILD_ROUTE_CONTROL 0
#endif
#pragma GCC optimize("O3")
#include <bits/stdc++.h>
// Inlined own library/graph-bfs.hpp.
#include <algorithm>
#include <cassert>
#include <vector>
// Pre-contest public source (created with generative AI):
// https://github.com/tokotoko7777/ahc-precontest-kit/blob/main/library/graph-bfs.hpp

struct GraphBfsResult {
  int start;
  std::vector<int> distance;
  std::vector<int> parent;

  bool reachable(int target) const {
    assert(0 <= target && target < static_cast<int>(parent.size()));
    return distance[target] != -1;
  }

  std::vector<int> path_to(int target) const {
    if (!reachable(target)) return {};
    std::vector<int> path;
    for (int vertex = target;; vertex = parent[vertex]) {
      path.push_back(vertex);
      if (vertex == start) break;
    }
    std::reverse(path.begin(), path.end());
    return path;
  }
};

// 重みなしグラフの最短距離を O(頂点数 + 辺数) で求める。
// graph[vertex] には、vertex から1辺で行ける頂点を入れる。
// 使い方:
// auto result = graph_bfs(graph, start);
// int distance = result.distance[goal];
// vector<int> path = result.path_to(goal);
inline GraphBfsResult graph_bfs(const std::vector<std::vector<int>>& graph,
                                int start) {
  const int n = static_cast<int>(graph.size());
  assert(0 <= start && start < n);

  GraphBfsResult result{start, std::vector<int>(n, -1),
                        std::vector<int>(n, -1)};
  std::vector<int> queue;
  queue.reserve(n);
  result.distance[start] = 0;
  result.parent[start] = start;
  queue.push_back(start);

  for (int head = 0; head < static_cast<int>(queue.size()); ++head) {
    const int vertex = queue[head];
    for (int next : graph[vertex]) {
      assert(0 <= next && next < n);
      if (result.distance[next] != -1) continue;
      result.distance[next] = result.distance[vertex] + 1;
      result.parent[next] = vertex;
      queue.push_back(next);
    }
  }
  return result;
}

using namespace std;
#ifndef AHC056_ALLOCATE
#define AHC056_ALLOCATE 1
#endif
#ifndef AHC056_ROUTE
#define AHC056_ROUTE 2
#endif
namespace {
using Clock=chrono::steady_clock;
constexpr char letters[]="UDLRS";
struct Rule{int c,q,a,s,d;};
struct Program{
  int C=1,Q=1;
  vector<int> initial;
  vector<Rule> rules;
  int cost()const{return C+Q;}
};
struct Problem{
  int n,k,t;
  vector<vector<int>> adj;
  vector<int> stops,positions,dirs;
  void read(){
    cin>>n>>k>>t;
    adj.resize(n*n);string s;
    auto edge=[&](int a,int b){adj[a].push_back(b);adj[b].push_back(a);};
    for(int y=0;y<n;++y){
      cin>>s;
      for(int x=0;x+1<n;++x)if(s[x]=='0')edge(y*n+x,y*n+x+1);
    }
    for(int y=0;y+1<n;++y){
      cin>>s;
      for(int x=0;x<n;++x)if(s[x]=='0')edge(y*n+x,(y+1)*n+x);
    }
    for(int i=0;i<k;++i){int y,x;cin>>y>>x;stops.push_back(y*n+x);}
    for(int i=1;i<k;++i){
      auto path=graph_bfs(adj,stops[i-1]).path_to(stops[i]);
      assert(path.size()>=2);
      for(int j=0;j+1<int(path.size());++j){
        positions.push_back(path[j]);
        int d=path[j+1]-path[j];
        dirs.push_back(d==-n?0:d==n?1:d==-1?2:3);
      }
    }
    assert(int(positions.size())<=t);
  }
  void reroute(const vector<vector<int>>& dist,int attempt,bool compressed){
    positions.clear();dirs.clear();
    vector<array<int,4>> reuse(n*n);
    mt19937 rng(895600+attempt);
    int last=4;
    for(int i=1;i<k;++i){
      const auto& reach=dist[i-1];
      for(int v=stops[i-1];v!=stops[i];){
        int next=-1,hd=-1,best=INT_MIN;
        for(int u:adj[v])if(reach[u]+1==reach[v]){
          const int diff=u-v,dir=diff==-n?0:diff==n?1:diff==-1?2:3;
          int score=int(rng()%97);
          if(compressed){
            score+=(attempt%2?65:120)*(dir==last);
            score+=(attempt%2?130:72)*int(reuse[v][dir]>0);
            score+=8*min(3,reuse[v][dir]);
          }
          if(score>best){next=u;hd=dir;best=score;}
        }
        assert(next>=0);
        ++reuse[v][hd];positions.push_back(v);dirs.push_back(hd);
        v=next;last=hd;
      }
    }
  }
  Program compile(int Q,int mode)const{
    Program out{1,Q,vector<int>(n*n),{}};
    vector<int> load(Q);
    unordered_map<uint64_t,pair<int,int>> intern;
    intern.reserve(positions.size()*2+1);
    const int len=positions.size();
    int next_q=0;
    auto phase=[&](int i){return mode==0?i*Q/len:i%Q;};
    for(int i=len-1;i>=0;--i){
      const int v=positions[i],dir=dirs[i],next_c=out.initial[v];
      const uint64_t triple=(uint64_t(next_c)*Q+next_q)*4+dir;
      int q=mode<2?phase(i):0;
      const uint64_t key=mode<2?triple*Q+q:triple;
      if(auto it=intern.find(key);it!=intern.end()){
        out.initial[v]=it->second.second;
        next_q=it->second.first;
        continue;
      }
      if(mode>=2){
        q=int(min_element(load.begin(),load.end())-load.begin());
        if(mode==3&&load[next_q]<=load[q]+1)q=next_q;
      }
      const int c=load[q]++;
      intern.emplace(key,pair{q,c});
      out.rules.push_back({c,q,next_c,next_q,dir});
      out.initial[v]=c;
      next_q=q;
    }
    out.C=max(1,*max_element(load.begin(),load.end()));
    auto map=[&](int q){return q==next_q?0:q==0?next_q:q;};
    for(auto& r:out.rules){r.q=map(r.q);r.s=map(r.s);}
    return out;
  }
  void print(const Program& best)const{
    cout<<best.C<<' '<<best.Q<<' '<<best.rules.size()<<'\n';
    for(int y=0;y<n;++y)for(int x=0;x<n;++x)
      cout<<best.initial[y*n+x]<<(x+1==n?'\n':' ');
    for(auto a:best.rules)cout<<a.c<<' '<<a.q<<' '<<a.a<<' '<<a.s<<' '<<letters[a.d]<<'\n';
  }
};
}

namespace {
#ifndef AHC056_MODE
#define AHC056_MODE 5  // 0: more ties, 1: strict, 2: closure, 3: ties+closure, 4: fixed predictive, 5: ties+predictive
#endif
#ifndef AHC056_TRACE
#define AHC056_TRACE 0
#endif
#ifndef AHC056_EXTRA_MS
#define AHC056_EXTRA_MS 42
#endif

// Flat interning for the *same* reverse compiler, with no use of unordered_map
// iteration and no change to the collision-free logical signature.
struct FlatCompile {
    size_t mask;
    vector<uint64_t> key;
    vector<int> symbol,state;
    vector<unsigned> stamp;
    unsigned epoch=0;
    explicit FlatCompile(size_t len){
        size_t q=1;while(q<3*len+7)q*=2;
        mask=q-1;key.resize(q);symbol.resize(q);state.resize(q);stamp.resize(q);
    }
    int find(uint64_t k) const {
        uint64_t z=k;
        z=(z^(z>>30))*0xbf58476d1ce4e5b9ULL;
        z=(z^(z>>27))*0x94d049bb133111ebULL;
        z^=z>>31;
        size_t h=z&mask;
        while(stamp[h]==epoch&&key[h]!=k)h=(h+1)&mask;
        return h;
    }
    Program compile(const Problem& p,int Q,int mode) {
        Program out{1,Q,vector<int>(p.n*p.n),{}};
        vector<int> load(Q);
        ++epoch;
        if(!epoch){ranges::fill(stamp,0);++epoch;}
        out.rules.reserve(p.positions.size());
        int next_q=0;
        const int len=p.positions.size();
        vector<int> head,link;
        if(mode>=4){head.assign((len+1)*4,-1);link.reserve(len);}
        for(int i=len-1;i>=0;--i){
            const int v=p.positions[i],d=p.dirs[i],a=out.initial[v];
            const uint64_t tri=(uint64_t(a)*Q+next_q)*4+d;
            int q=mode==0?i*Q/len:mode==1?i%Q:0;
            const uint64_t k=mode<2?tri*Q+q:tri;
            const int h=find(k);
            if(stamp[h]==epoch) {
                out.initial[v]=symbol[h];next_q=state[h];
                continue;
            }
            if(mode>=2) {
                q=mode==2?int(out.rules.size())%Q:int(min_element(load.begin(),load.end())-load.begin());
                if((mode==3||mode==5)&&load[next_q]<=load[q]+1)q=next_q;
                if(mode>=4&&i>0&&p.positions[i-1]!=v) {
                    // The earlier chronological step will try to write q as
                    // its next state. A present signature for that step gives
                    // a real intern hit, not a heuristic color similarity.
                    const int lo=*min_element(load.begin(),load.end());
                    int best=INT_MIN;
                    const int previous_group=out.initial[p.positions[i-1]]*4+p.dirs[i-1];
                    for(int j=head[previous_group];j>=0;j=link[j]){
                        const Rule& known=out.rules[j];int candidate=known.s;
                        const int extra=load[candidate]-lo;
                        if(extra>(mode==4?1:2))continue;
                        int future=0;
                        if(i>1&&p.positions[i-2]!=p.positions[i-1]) {
                            int v2=p.positions[i-2], a2=v2==v?load[candidate]:out.initial[v2];
                            uint64_t key2=(uint64_t(a2)*Q+known.q)*4+p.dirs[i-2];
                            future=stamp[find(key2)]==epoch;
                        }
                        const int value=4*future-3*extra+(candidate==next_q);
                        if(value>best||(value==best&&candidate<q)){best=value;q=candidate;}
                    }
                }
            }
            const int c=load[q]++;
            stamp[h]=epoch;key[h]=k;symbol[h]=c;state[h]=q;
            if(mode>=4) {
                const int group=a*4+d;
                link.push_back(head[group]);head[group]=int(out.rules.size());
            }
            out.rules.push_back({c,q,a,next_q,d});
            out.initial[v]=c;next_q=q;
        }
        out.C=max(1,*max_element(load.begin(),load.end()));
        auto map=[&](int q){return q==next_q?0:q==0?next_q:q;};
        for(auto& r:out.rules){r.q=map(r.q);r.s=map(r.s);}
        return out;
    }
};
// The last chronological write to any cell is unobserved. Until a chosen
// rule is reused at a nonfinal visit, its output color is free.
// Bounded transactional look-behind. Inspect only rules already materialized
// by the reverse compiler; temporary colors and first binds must roll back.
#ifndef ROAD56_MODE
#define ROAD56_MODE 0
#endif
#ifndef ROAD56_CACHE
#define ROAD56_CACHE 0
#endif
struct Road056{
    const Problem& p;
    vector<vector<int>> ds;
    vector<int> leg,start;
    const vector<int>* fixed=nullptr;
    const vector<char>* pin=nullptr;
    mutable vector<array<uint16_t,5>> cache;
    explicit Road056(const Problem& a):p(a){
        for(int j=0;j+1<int(p.stops.size());++j){
            ds.push_back(graph_bfs(p.adj,p.stops[j]).distance);
            start.push_back(leg.size());
            int m=ds.back()[p.stops[j+1]];
            leg.insert(leg.end(),m,j);
        }
        assert(leg.size()==p.positions.size());
        if constexpr(ROAD56_CACHE)cache.resize(ds.size()*p.adj.size());
    }
    int loc(int j)const{return j<int(p.positions.size())?p.positions[j]:p.stops.back();}
    int dir(int u,int v)const{
        int dif=v-u;
        return dif==-p.n?0:dif==p.n?1:dif==-1?2:3;
    }
    template<class F>void from(int i,int dest,F visit)const{
        if(i<0)return;
        int j=leg[i],need=i-start[j];
        if(ds[j][dest]!=need+1)return;
        if(fixed&&(!pin||(*pin)[j])){
            int v=(*fixed)[i];
            if(ds[j][v]==need&&find(p.adj[dest].begin(),p.adj[dest].end(),v)!=p.adj[dest].end())
              visit(v,dir(v,dest));
            return;
        }
        if constexpr(ROAD56_CACHE){
            auto& row=cache[j*p.adj.size()+dest];
            if(!row[0]){
                int k=1;
                for(int u:p.adj[dest])if(ds[j][u]==need)row[k++]=(u<<2)|dir(u,dest);
                row[0]=k;
            }
            for(int k=1;k<row[0];++k)visit(row[k]>>2,row[k]&3);
        }else for(int u:p.adj[dest])if(ds[j][u]==need)visit(u,dir(u,dest));
    }
};

template<class RoadT=Road056,int DirN=4> struct ReuseProbe056 {
    const Problem& p;
    Program& a;
    const FlatCompile& map;
    const vector<int>& head;
    const vector<int>& open;
    const vector<int>& next_rule;
    int Q, left=0;
    int64_t nodes=0,tests=0;
    struct Bind {int id,color;};
    array<Bind,16> taken{};
    int n_taken=0;
    int requirement(int id)const{
        for(int i=n_taken-1;i>=0;--i)if(taken[i].id==id)return taken[i].color;
        return a.rules[id].a;
    }
    int advance(int i,int state,int depth){
        if(depth<=0||i<0||left<=0)return 0;
        --left;++nodes;
        const auto v=p.positions[i],d=p.dirs[i],color=a.initial[v],f=state*DirN+d;
        if(color>=0){
            uint64_t key=(uint64_t(color)*Q+state)*DirN+d;
            int h=map.find(key),id=-1;
            if(map.stamp[h]==map.epoch)id=map.symbol[h];
            else if(open[f]>=0){
                id=open[f];
                if(int expected=requirement(id);expected>=0&&expected!=color)return 0;
            }
            if(id<0)return 0;
            const bool bind=color>=0&&requirement(id)<0;
            if(bind)taken[n_taken++]={id,color};
            a.initial[v]=a.rules[id].c;
            int k=1+advance(i-1,a.rules[id].q,depth-1);
            a.initial[v]=color;
            if(bind)--n_taken;
            return k;
        }
        int best=0;
        for(int id=head[f],seen=0;id>=0&&seen++<PROBE_FAN&&left>0;id=next_rule[id]){
            a.initial[v]=a.rules[id].c;
            best=max(best,1+advance(i-1,a.rules[id].q,depth-1));
            if(best==depth)break;
        }
        a.initial[v]=color;
        return best;
    }
    const RoadT* road=nullptr;
    int seek(int i,int dest,int state,int depth){
        if(depth<=0||i<0||left<=0)return 0;
        int best=0;
        road->from(i,dest,[&](int v,int d){
            if(left<=0||best==depth)return;
            --left;++nodes;
            const int color=a.initial[v],f=state*DirN+d;
            if(color>=0){
                const auto key=(uint64_t(color)*Q+state)*DirN+d;
                int h=map.find(key),id=-1;
                if(map.stamp[h]==map.epoch)id=map.symbol[h];
                else if(open[f]>=0){
                    id=open[f];
                    if(int expected=requirement(id);expected>=0&&expected!=color)return;
                }
                if(id<0)return;
                const bool bind=requirement(id)<0;
                if(bind)taken[n_taken++]={id,color};
                a.initial[v]=a.rules[id].c;
                best=max(best,1+seek(i-1,v,a.rules[id].q,depth-1));
                a.initial[v]=color;
                if(bind)--n_taken;
            }else{
                for(int id=head[f],seen=0;id>=0&&seen++<PROBE_FAN&&left>0;id=next_rule[id]){
                    a.initial[v]=a.rules[id].c;
                    best=max(best,1+seek(i-1,v,a.rules[id].q,depth-1));
                    if(best==depth)break;
                }
                a.initial[v]=color;
            }
        });
        return best;
    }
    int node_edge(int i,int v,int q,int c){
        ++tests;left=PROBE_NODES;
        const int old=a.initial[v];
        a.initial[v]=c;
        const int fit=seek(i-1,v,q,PROBE_DEPTH);
        a.initial[v]=old;
        assert(n_taken==0);
        return fit;
    }

    int fresh(int i,int q,int c){
        if(road)return node_edge(i,p.positions[i],q,c);
        ++tests;left=PROBE_NODES;
        auto v=p.positions[i],old=a.initial[v];
        a.initial[v]=c;
        const int k=advance(i-1,q,PROBE_DEPTH);
        a.initial[v]=old;
        assert(n_taken==0);
        return k;
    }
};

struct WildCompile {
    FlatCompile map;
    int64_t route_delta=0,used_depth=0,attempts=0,entries=0,unobserved=0,reused=0,bound=0,checks=0,nodes=0,rescue=0;
    explicit WildCompile(int m):map(m){}
    int64_t guard_redirect=0,guard_visits=0;
    int stay_failure=-1;
    template<class RoadT=Road056,int DirN=4> Program compile(Problem& p,int Q,int style,const RoadT* road=nullptr,int cap=INT_MAX,int guard=0){
        ++attempts;stay_failure=-1;
        int len=p.positions.size(),n=p.n*p.n;
        Program a{1,Q,vector<int>(n,-1),{}};
        vector<int> load(Q),by_signature(Q*DirN,-1),open(Q*DirN,-1),h((len+1)*DirN,-1),
                    bound_next,all_next;
        bound_next.reserve(len);all_next.reserve(len);a.rules.reserve(len);
        ++map.epoch;
        if(!map.epoch){ranges::fill(map.stamp,0);++map.epoch;}
        auto key=[&](int c,int s,int d){return (uint64_t(c)*Q+s)*DirN+d;};
        auto set=[&](int id,int color){
            auto& r=a.rules[id];
            r.a=color;
            int f=r.s*DirN+r.d;
            assert(open[f]==id);
            open[f]=-1;
            int g=color*DirN+r.d;
            bound_next[id]=h[g];h[g]=id;
            auto k=key(color,r.s,r.d);
            int i=map.find(k);
            assert(map.stamp[i]!=map.epoch);
            map.stamp[i]=map.epoch;map.key[i]=k;map.symbol[i]=id;
        };
        auto existing=[&](int color,int state,int d){
            const int g=state*DirN+d;
            if(color<0)return by_signature[g]>=0;
            if(open[g]>=0&&style!=1)return true;
            return map.stamp[map.find(key(color,state,d))]==map.epoch;
        };
        auto previous_quality=[&](int i,int v,int before,int q,int c){
            if(i<=0||before==v)return 0;
            const int col=a.initial[before],dir=p.dirs[i-1],f=q*DirN+dir;
            int r=-1,x=0;
            if(col<0){r=by_signature[f];x+=r>=0?11:0;}
            else{
                int id=map.find(key(col,q,dir));
                if(map.stamp[id]==map.epoch){r=map.symbol[id];x+=12;}
                else if(open[f]>=0&&style!=1){r=open[f];x+=10;}
            }
            if(r>=0&&i>1&&p.positions[i-2]!=before){
                const int u=p.positions[i-2];
                x+=4*existing(u==v?c:a.initial[u],a.rules[r].q,p.dirs[i-2]);
            }
            return x;
        };
        ReuseProbe056<RoadT,DirN> probe{p,a,map,by_signature,open,all_next,Q};
        probe.road=road;
        int next=0;
        for(int i=len-1;i>=0;--i){
            if(road){
                const int dest=road->loc(i+1),old=p.positions[i];
                int nv=-1,nd=-1,bx=INT_MIN,bdepth=0;
                int least=-1;
                road->from(i,dest,[&](int v,int d){
                    const int color=a.initial[v],f=next*DirN+d;
                    int id=-1,dep=0;
                    if(color>=0){
                        int m=map.find(key(color,next,d));
                        if(map.stamp[m]==map.epoch)id=map.symbol[m];
                        else if(open[f]>=0)id=open[f];
                        if constexpr(ROAD56_MODE>=2)if(id>=0)dep=probe.node_edge(i,v,a.rules[id].q,a.rules[id].c);
                    }else{
                        id=by_signature[f];
                        if constexpr(ROAD56_MODE>=2){
                            for(int j=id,jj=0;j>=0&&jj++<3;j=all_next[j]){
                                dep=max(dep,probe.node_edge(i,v,a.rules[j].q,a.rules[j].c));
                                if(dep==PROBE_DEPTH)break;
                            }
                        }
                    }
                    if constexpr(ROAD56_MODE>=2)if(id<0){
                        if(least<0)least=int(min_element(load.begin(),load.end())-load.begin());
                        dep=probe.node_edge(i,v,least,load[least]);
                    }
                    const int score=128*(int(id>=0)+dep)+16*(id>=0)+4*(d==p.dirs[i])+int(v==old);
                    if(score>bx)nv=v,nd=d,bx=score,bdepth=dep;
                });
                assert(nv>=0);
                route_delta+=(nv!=old);
                used_depth+=bdepth;
                p.positions[i]=nv;p.dirs[i]=nd;
                if(i>0) {
                    const int before=p.positions[i-1];
                    int back=-1,bd=-1;
                    road->from(i-1,nv,[&](int u,int d){
                        if(back<0||u==before)back=u,bd=d;
                    });
                    assert(back>=0);
                    p.positions[i-1]=back;p.dirs[i-1]=bd;
                }
            }

            int v=p.positions[i],color=a.initial[v],d=p.dirs[i],f=next*DirN+d;
            int previous=i?p.positions[i-1]:-1,id=-1;
            if(color>=0){
                int slot=map.find(key(color,next,d));
                if(map.stamp[slot]==map.epoch)id=map.symbol[slot];
                else if(open[f]>=0&&style!=1){id=open[f];set(id,color);++bound;}
            }else{
                ++unobserved;
                if(style==1){
                    int x=map.find(key(0,next,d));
                    if(map.stamp[x]==map.epoch)id=map.symbol[x];
                }
                if(style!=3){
                    int ms=INT_MIN;
                    array<pair<int,int>,PROBE_TIE> top;
                    top.fill({INT_MIN,-1});
                    for(int j=by_signature[f],count=0;j>=0&&count++<14;j=all_next[j]){
                        const auto& r=a.rules[j];
                        if(style==1&&r.a!=0)continue;
                        const int value=previous_quality(i,v,previous,r.q,r.c)*4-(r.a<0?0:1);
                        if(value>ms){id=j;ms=value;}
                        if constexpr(PROBE_MODE&1){
                            if(style!=1&&value>0){
                                pair<int,int> v{value,j};
                                for(auto& x:top)if(v.first>x.first)swap(x,v);
                            }
                        }
                    }
                    if constexpr(PROBE_MODE&1){
                        if(top.size()>1&&top[1].second>=0){
                            const int initial=id;
                            int high=INT_MIN;
                            for(auto [cheap,j]:top)if(j>=0){
                                const auto& r=a.rules[j];
                                int val=probe.fresh(i,r.q,r.c)*128+cheap;
                                if(val>high){id=j;high=val;}
                            }
                            rescue+=id!=initial;
                        }
                    }
                }
            }
            if(id>=0){
                ++reused;a.initial[v]=a.rules[id].c;next=a.rules[id].q;continue;
            }
            int least=int(min_element(load.begin(),load.end())-load.begin()),opt=least,ms=INT_MIN;
            array<pair<int,int>,PROBE_TIE> options;
            options.fill({INT_MIN,-1});
            auto visit_q=[&](int q){
                if(guard==3&&load[q]>=cap)return;
                const int slack=load[q]-load[least];
                if(slack>(style==4?3:2))return;
                int value=previous_quality(i,v,previous,q,load[q])-5*slack+(q==next);
                if(value>ms||(value==ms&&q<opt)){ms=value;opt=q;}
                if constexpr(PROBE_MODE&2){
                    if(style!=1&&value>0){
                        for(auto rank:options)if(rank.second==q)return;
                        pair<int,int> v{value,q};
                        for(auto& rank:options)if(make_pair(v.first,-v.second)>make_pair(rank.first,-rank.second))swap(rank,v);
                    }
                }
            };
            if constexpr(WILD_FAST){
                visit_q(least);visit_q(next);
                if(i>0&&previous!=v){
                    const int col=a.initial[previous],dir=p.dirs[i-1];
                    if(col<0){
                        for(int q=0;q<Q;++q)if(by_signature[q*DirN+dir]>=0)visit_q(q);
                    }else{
                        for(int j=h[col*DirN+dir];j>=0;j=bound_next[j])visit_q(a.rules[j].s);
                        if(style!=1)for(int q=0;q<Q;++q)if(open[q*DirN+dir]>=0)visit_q(q);
                    }
                }
            }else for(int q=0;q<Q;++q)visit_q(q);
            if constexpr(PROBE_MODE&2){
                if(options.size()>1&&options[1].second>=0){
                    const int initial=opt;
                    int high=INT_MIN;
                    for(auto [cheap,q]:options)if(q>=0){
                        int val=probe.fresh(i,q,load[q])*9+cheap;
                        if(val>high){opt=q;high=val;}
                    }
                    rescue+=opt!=initial;
                }
            }
            if(guard){
                ++guard_visits;
                if(guard==2&&load[opt]>=cap&&load[least]<cap){opt=least;++guard_redirect;}
                if(load[opt]>=cap){stay_failure=i;a.C=INT_MAX/4;return a;}
            }
            int c=load[opt]++;
            id=a.rules.size();a.rules.push_back({c,opt,-1,next,d});
            all_next.push_back(by_signature[f]);by_signature[f]=id;
            bound_next.push_back(-1);
            ++entries;
            if(color>=0){
                const int old=open[f];
                open[f]=id;set(id,color);open[f]=old;
            }else if(style==1){
                const int old=open[f];
                open[f]=id;set(id,0);open[f]=old;
            }else if(open[f]<0)open[f]=id;
            a.initial[v]=c;next=opt;
        }
        checks+=probe.tests;nodes+=probe.nodes;
        a.C=max(1,*max_element(load.begin(),load.end()));
        auto conv=[&](int q){return q==next?0:q==0?next:q;};
        for(auto& r:a.rules){
            if(r.a<0)r.a=0;
            r.q=conv(r.q);r.s=conv(r.s);
        }
        for(int& x:a.initial)if(x<0)x=0;
        return a;
    }
};

struct Stats056 {
    int route=0,compiled=0,active_drop=0;
    int candidates=0,accepted=0,forced_accepted=0,extra_unions=0,conflicts=0,sweeps=0;
    int64_t scans=0;
    uint64_t warm_trace=0, final_trace=0;
};
// Capture the exact pre-finish trace and drop unused labels/rows. This stage is
// not attributed to closure. Unvisited initially colored cells may be set to 0.
struct Trace {uint64_t digest=0; int length=0; Program active;};
static Trace exercised(const Problem& p,const Program& prog,bool materialize,
                       vector<int>* get_pos=nullptr,vector<int>* get_dir=nullptr) {
    Trace ret;auto& a=ret.active;
    vector<int> table(prog.C*prog.Q,-1);
    for(int i=0;i<int(prog.rules.size());++i) {
        const auto& r=prog.rules[i];int id=r.c*prog.Q+r.q;
        assert(table[id]<0);table[id]=i;
    }
    vector<int> col=prog.initial;
    vector<char> hit(p.n*p.n),used(prog.rules.size());
    vector<int> cs(prog.C,-1),qs(prog.Q,-1);
    int pos=p.stops[0],q=0,stop=1;
    uint64_t hh=1469598103934665603ULL;
    for(int i=0;i<p.t&&stop<p.k;++i) {
        int id=table[col[pos]*prog.Q+q];
        if(id<0)break;
        const auto& r=prog.rules[id];
        used[id]=1;hit[pos]=1;
        if(get_pos)get_pos->push_back(pos);
        if(get_dir)get_dir->push_back(r.d);
        hh=(hh^uint64_t(1+pos*5+r.d))*1099511628211ULL;
        ++ret.length;
        col[pos]=r.a;q=r.s;
        if(r.d<4){
            const int d[]={-p.n,p.n,-1,1}, next=pos+d[r.d];
            if(find(p.adj[pos].begin(),p.adj[pos].end(),next)!=p.adj[pos].end())pos=next;
        }
        if(pos==p.stops[stop])++stop;
    }
    assert(stop==p.k);
    ret.digest=hh;
    if(!materialize)return ret;
    a.C=0;a.Q=1;qs[0]=0;
    for(int id=0;id<int(prog.rules.size());++id)if(used[id]){
        const auto& r=prog.rules[id];
        if(cs[r.c]<0)cs[r.c]=a.C++;
        if(cs[r.a]<0)cs[r.a]=a.C++;
        if(qs[r.q]<0)qs[r.q]=a.Q++;
        if(qs[r.s]<0)qs[r.s]=a.Q++;
    }
    a.initial.assign(p.n*p.n,0);
    for(int v=0;v<p.n*p.n;++v)if(hit[v]){
        assert(cs[prog.initial[v]]>=0);
        a.initial[v]=cs[prog.initial[v]];
    }
    for(int i=0;i<int(prog.rules.size());++i)if(used[i]){
        Rule r=prog.rules[i];
        a.rules.push_back({cs[r.c],qs[r.q],cs[r.a],qs[r.s],r.d});
    }
    assert(a.C>=1&&a.cost()<=prog.cost());
    return ret;
}
struct Parts056 {
    vector<int> color,state;
    int C,Q;
    Parts056(int c,int q):color(c,-1),state(q,-1),C(c),Q(q){}
    static int find(const vector<int>& a,int k){
        while(a[k]>=0)k=a[k];return k;
    }
    static bool unite(vector<int>& a,int& classes,int u,int v){
        u=find(a,u);v=find(a,v);if(u==v)return false;
        if(a[u]>a[v])swap(u,v);
        a[u]+=a[v];a[v]=u;--classes;
        return true;
    }
    int score()const{return C+Q;}
    bool seed(int sort,int a,int b){
        return sort==0?unite(color,C,a,b):unite(state,Q,a,b);
    }
};
struct Quotient056 {
    const Program& a;
    vector<unsigned> seen;
    vector<int> first,cr,qr;
    unsigned round=0;
    explicit Quotient056(const Program& p):a(p),seen(p.C*p.Q),first(seen.size()),cr(a.C),qr(a.Q){}
    // -1 = direction contradiction; -2 = equality needs closure in strict arm.
    // For each set of equal inputs, equality of both outputs is necessary.
    // Build the input keys from the parents at the start of the pass.
    int close(Parts056& w,bool strict,int64_t& scans) {
        int extra=0;
        for(;;){
            ++round;
            if(!round){ranges::fill(seen,0);++round;}
            for(int i=0;i<a.C;++i)cr[i]=Parts056::find(w.color,i);
            for(int i=0;i<a.Q;++i)qr[i]=Parts056::find(w.state,i);
            const int score=w.score();
            for(int j=0;j<int(a.rules.size());++j){
                const auto& r=a.rules[j];
                const int key=cr[r.c]*a.Q+qr[r.q];++scans;
                if(seen[key]!=round){seen[key]=round;first[key]=j;continue;}
                const auto& s=a.rules[first[key]];
                if(s.d!=r.d)return -1;
                if(strict&&(cr[s.a]!=cr[r.a]||qr[s.s]!=qr[r.s]))return -2;
                extra+=Parts056::unite(w.color,w.C,r.a,s.a);
                extra+=Parts056::unite(w.state,w.Q,r.s,s.s);
            }
            if(w.score()==score)return extra;
        }
    }
    Program emit(const Parts056& w) const {
        Program out;
        out.C=w.C;out.Q=w.Q;
        vector<int> ci(a.C,-1),qi(a.Q,-1);
        const int q0=Parts056::find(w.state,0);
        qi[q0]=0;
        int c=0,q=1;
        for(int i=0;i<a.C;++i)if(w.color[i]<0)ci[i]=c++;
        for(int i=0;i<a.Q;++i)if(w.state[i]<0&&i!=q0)qi[i]=q++;
        assert(c==w.C&&q==w.Q);
        for(int i=0;i<a.C;++i)if(w.color[i]>=0)ci[i]=ci[Parts056::find(w.color,i)];
        for(int i=0;i<a.Q;++i)if(w.state[i]>=0)qi[i]=qi[Parts056::find(w.state,i)];
        out.initial.reserve(a.initial.size());
        for(int x:a.initial)out.initial.push_back(ci[x]);
        vector<int> done(out.C*out.Q,-1);
        for(const auto& r:a.rules){
            Rule s{ci[r.c],qi[r.q],ci[r.a],qi[r.s],r.d};
            const int k=s.c*out.Q+s.q;
            if(done[k]>=0){
                const auto& t=out.rules[done[k]];
                assert(t.a==s.a&&t.s==s.s&&t.d==s.d);
            } else {
                done[k]=out.rules.size();out.rules.push_back(s);
            }
        }
        return out;
    }
    Parts056 sweep(bool strict,int order,int limit,Clock::time_point deadline,Stats056& diag) {
        struct Pair {int sort,i,j,weight;};
        vector<Pair> pairs;
        pairs.reserve((a.C*(a.C-1)+a.Q*(a.Q-1))/2);
        vector<int> dc(a.C),dq(a.Q);
        for(auto r:a.rules)++dc[r.c],++dq[r.q];
        mt19937 rng(85638071u+order);
        for(int k=0;k<2;++k){
            const auto& d=k?dq:dc;
            for(int i=0;i<int(d.size());++i)for(int j=0;j<i;++j){
                int score=min(d[i],d[j]);
                const int noise=rng()%97;
                int w=order%4==0 ? score*128+noise : order%4==1 ? noise :
                       order%4==2 ? -score*128+noise : (d[i]+d[j])*32+noise;
                pairs.push_back({k,i,j,w});
            }
        }
        sort(pairs.begin(),pairs.end(),[](auto a,auto b){
            return tuple(a.weight,a.sort,a.i,a.j)<tuple(b.weight,b.sort,b.i,b.j);
        });
        Parts056 here(a.C,a.Q),trial=here;
        int attempted=0;
        ++diag.sweeps;
        for(auto p:pairs) {
            if((attempted&7)==0&&Clock::now()>=deadline)break;
            if(attempted>=limit)break;
            const auto& old=p.sort?here.state:here.color;
            if(Parts056::find(old,p.i)==Parts056::find(old,p.j))continue;
            trial=here;
            trial.seed(p.sort,p.i,p.j);
            ++attempted;++diag.candidates;
            const int more=close(trial,strict,diag.scans);
            if(more<0){diag.conflicts+=more==-1;continue;}
            assert(here.score()-trial.score()==more+1);
            ++diag.accepted;
            diag.forced_accepted+=more>0;
            diag.extra_unions+=more;
            swap(trial,here);
        }
        return here;
    }
};
static Program fixed_sweep(const Problem& p,const Program& initial,bool strict,int pass,
                           int proposal_cap,Clock::time_point deadline,Stats056& diag) {
    auto trace=exercised(p,initial,true);
    const int drop=initial.cost()-trace.active.cost();
    diag.active_drop+=drop;
    Quotient056 quotient(trace.active);
    auto parts=quotient.sweep(strict,pass,proposal_cap,deadline,diag);
    auto result=quotient.emit(parts);
    const auto checked=exercised(p,result,false);
    assert(checked.digest==trace.digest&&checked.length==trace.length);
    return result;
}
namespace joint56 {
using I=long long;
uint64_t mix(uint64_t z){
 z=(z^(z>>30))*0xbf58476d1ce4e5b9ULL;z=(z^(z>>27))*0x94d049bb133111ebULL;return z^(z>>31);
}
struct Path { vector<int> pos,dir; };
struct Step {int v,d,q,c,id;};
struct Route {
 const Problem& p;
 const Road056& rd;
 const vector<vector<int>>& goal_dist;
 vector<int> end, dirs_deg;
 vector<vector<vector<int>>> layer;
 vector<array<int,4>> to;
 Route(const Problem& prob,const Road056& r,const vector<vector<int>>& gd):p(prob),rd(r),goal_dist(gd){
  const int n=p.n*p.n;to.resize(n);
  for(int v=0;v<n;++v){to[v].fill(-1);for(int u:p.adj[v])to[v][rd.dir(v,u)]=u;}
  for(int j=0;j<p.k-1;++j){
   const auto& d=rd.ds[j];const auto& e=goal_dist[j];const int ln=d[p.stops[j+1]];
   end.push_back(rd.start[j]+ln);
   auto& bins=layer.emplace_back(ln+1);for(int v=0;v<n;++v)if(d[v]>=0&&d[v]+e[v]==ln)bins[d[v]].push_back(v);
  }
 }
 bool alternate(int l)const{return ranges::any_of(layer[l],[](const auto& a){return a.size()>1;});}
 bool same(const Path& a,const Path& b,int l)const {
   for(int i=rd.start[l];i<end[l];++i)if(a.pos[i]!=b.pos[i]||a.dir[i]!=b.dir[i])return false;
   return true;
 }
 void copy_leg(Path& out,const Path& from,int l) const {
   for(int i=rd.start[l];i<end[l];++i)out.pos[i]=from.pos[i],out.dir[i]=from.dir[i];
 }
 void check(const Path& v) const {
   assert(v.pos.size()==rd.leg.size()&&v.dir.size()==v.pos.size());
   for(int j=0;j<p.k-1;++j)
    for(int i=rd.start[j];i<end[j];++i){
     int x=v.pos[i],d=v.dir[i];assert(rd.ds[j][x]==i-rd.start[j]);
     assert(goal_dist[j][x]==end[j]-i);assert(d>=0&&d<4);
     if(i==rd.start[j])assert(x==p.stops[j]);
     assert(to[x][d]==(i+1==end[j]?p.stops[j+1]:v.pos[i+1]));
    }
 }
};
struct Force{int a=-1,b=-1,c=-1,state=-1;vector<int> leg;};
struct Readout {
 const Route& r;
 const Program& a;
 Path path;
 vector<Step> t;
 vector<vector<int>> legs,visits;
 vector<int> column;
 vector<Force> pool;
 int flexibility=0,peak=0,with_multi=0,freed_cross=0;
 explicit Readout(const Route& route,const Program& prog):r(route),a(prog),legs(a.rules.size()),visits(r.to.size()),column(a.Q){
  vector<int> ix(a.C*a.Q,-1),paint=a.initial;
  for(int id=0;id<int(a.rules.size());++id){auto z=a.rules[id];assert(ix[z.c*a.Q+z.q]<0);ix[z.c*a.Q+z.q]=id;}
  int v=r.p.stops[0],q=0,goal=1;
  for(int i=0;goal<r.p.k&&i<int(r.rd.leg.size());++i){
   const int k=ix[paint[v]*a.Q+q];assert(k>=0);auto z=a.rules[k];
   t.push_back({v,z.d,q,paint[v],k});path.pos.push_back(v);path.dir.push_back(z.d);visits[v].push_back(i);
   const int j=goal-1;assert(j==r.rd.leg[i]);
   if(legs[k].empty()||legs[k].back()!=j)legs[k].push_back(j);
   assert(z.d>=0&&z.d<4);paint[v]=z.a;q=z.s;v=r.to[v][z.d];assert(v>=0);
   if(v==r.p.stops[goal])++goal;
  }
  assert(goal==r.p.k);r.check(path);
  for(int id=0;id<int(legs.size());++id)if(!legs[id].empty())++column[a.rules[id].q];
  peak=*max_element(column.begin(),column.end());
  vector<char> able(r.p.k-1);
  for(int l=0;l<r.p.k-1;++l)if((able[l]=r.alternate(l)))++flexibility;
  vector<vector<int>> by_q(a.Q);
  for(int k=0;k<int(legs.size());++k) if(!legs[k].empty()&&legs[k].size()<=4&&ranges::all_of(legs[k],[&](int l){return able[l];})){
    by_q[a.rules[k].q].push_back(k);with_multi+=legs[k].size()>=2;
  }
  for(int q=0;q<a.Q;++q){
    if(column[q]+2<peak)continue;
    auto& rr=by_q[q];
    for(size_t i=0;i<rr.size();++i){
      const int j=rr[i];const auto& one=legs[j];
      if(one.size()>1){pool.push_back({j,-1,-1,q,one});++freed_cross;}
      for(size_t j0=0;j0<i;++j0){
        const int k=rr[j0];vector<int> group;
        ranges::set_union(one,legs[k],back_inserter(group));
        if(group.size()<2||group.size()>4)continue;
        pool.push_back({j,k,-1,q,move(group)});
      }
    }
  }
 }
 Force draw(int serial)const {
   if(pool.empty())return {};
   // Most records are combinations of two single-leg rows; deliberately
   // interleave rows with genuinely shared users, without selecting witnesses
   // from later observed scores.
   uint64_t v=mix(0x6894f221ULL+serial);const Force* choice=nullptr;
   auto prefer=[&](const Force& x){
      return int(x.leg.size()==2)*512+column[x.state]*16+int(x.b>=0)*3+int(legs[x.a].size()>1);
   };
   for(int z=0;z<4;++z){
      const auto& cc=pool[v%pool.size()];if(!choice||prefer(cc)>prefer(*choice))choice=&cc;v=mix(v+1);
   }
   return *choice;
 }
};
struct Tape {
 Force f;
 vector<char> chosen,vanish;
 vector<short> kept;
 vector<vector<int>> future;
 vector<int> near_dir;
 vector<uint64_t> surviving;
 vector<int> wild;
 int drop=0,cross=0;
 Tape(const Readout& b,Force f0):f(move(f0)),chosen(b.r.p.k-1),vanish(b.a.rules.size()),kept(b.r.to.size()*4),
       future(b.r.to.size()),near_dir(b.a.Q*4),wild(b.a.Q*4){
  for(int j:f.leg)chosen[j]=1;
  for(int i=0;i<int(b.a.rules.size());++i)if(!b.legs[i].empty()){
   bool removed=ranges::all_of(b.legs[i],[&](int l){return chosen[l];});vanish[i]=removed;
   const auto z=b.a.rules[i];
   if(removed&&z.q==f.state){++drop;cross+=b.legs[i].size()>1;}
   if(!removed){
    surviving.push_back((uint64_t(z.a)*b.a.Q+z.s)*4+z.d);
    ++wild[z.s*4+z.d];++near_dir[z.q*4+z.d];
   }
  }
  ranges::sort(surviving);surviving.erase(unique(surviving.begin(),surviving.end()),surviving.end());
  for(int i=0;i<int(b.t.size());++i)if(!chosen[b.r.rd.leg[i]]){
   const auto z=b.t[i];++kept[z.v*4+z.d];future[z.v].push_back(i);
  }
 }
};
struct KeyGrid{
 vector<short> count;
 KeyGrid(const Readout& b):count(b.r.to.size()*4){}
 void add(const Path& x,const Route& r,int leg,int delta) {
   for(int i=r.rd.start[leg];i<r.end[leg];++i)count[x.pos[i]*4+x.dir[i]]+=delta;
 }
};
struct Scratch {
 vector<array<int,5>> cost;
 vector<array<signed char,5>> best;
 explicit Scratch(int n):cost(n),best(n){}
 void change(const Readout& b,const Tape& k,int leg,int serial,int mode,const KeyGrid& sharing,Path& out) {
   const auto& r=b.r;
   const auto& bin=r.layer[leg];
   const int start=r.rd.start[leg],last=r.end[leg],len=last-start,n=r.to.size();
   assert(bin.size()==size_t(len+1)&&int(cost.size())==n);
   const uint64_t tape=mix(0xddbc03821ULL+serial*128+leg);
   // At least the chosen branch must differ even when the proxy likes the
   // old whole route. Find an old step whose source has an alternate DAG arc.
   vector<int> fork;
   for(int i=start;i<last;++i) {
    int v=b.t[i].v,d0=b.t[i].d;
    for(int d=0;d<4;++d){
     int u=r.to[v][d];
     if(d!=d0&&u>=0&&r.goal_dist[leg][u]==last-i-1){
      fork.push_back(i);break;
     }
    }
   }
   assert(!fork.empty());
   int when=fork[mix(tape+1)%fork.size()];
   if(mode>=1)for(int k0=0;k0<3;++k0){
    auto alt=fork[mix(tape+4+k0)%fork.size()];
    auto rank=[&](int i){const auto z=b.t[i];return 2*int(k.vanish[z.id]&&z.q==k.f.state)+int(z.id==k.f.a||z.id==k.f.b);};
    if(rank(alt)>rank(when))when=alt;
   }
   auto make=[&](bool impose){
    cost[bin.back().front()].fill(0);
    for(int j=len-1;j>=0;--j){
     int i=start+j;auto old=b.t[i];auto row=b.a.rules[old.id];
     for(int v:bin[j]){
      cost[v].fill(INT_MIN/4);best[v].fill(-1);
      int prior=0;
      const auto& occ=k.future[v];
      auto it=lower_bound(occ.begin(),occ.end(),i+1);
      if(it!=occ.end())prior=1+b.t[*it].c;
      for(int d=0;d<4;++d){
       int u=r.to[v][d];if(u<0||r.goal_dist[leg][u]!=len-j-1)continue;
       if(impose&&i==when&&v==b.t[i].v&&d==b.t[i].d)continue;
       int w=int(mix(tape+v*13+d+i*4139)%23);
       // Compare against same route construction with directed reuse but
       // no chosen-column debt or shared changes.
       w+=3*min(3,int(k.kept[v*4+d]));
       if(mode>=1){
        int sig= prior ? ranges::binary_search(k.surviving,(uint64_t(prior-1)*b.a.Q+row.s)*4+d) : k.wild[row.s*4+d]>0;
        w+=8*sig+2*min(3,k.near_dir[old.q*4+d]);
        if(k.vanish[old.id]&&old.q==k.f.state)
         w-=int(d==old.d)*(4+4*int(old.id==k.f.a||old.id==k.f.b));
       }
       if(mode>=2)w+=6*min(3,int(sharing.count[v*4+d]));
       int val=w+cost[u][d];
       for(int last_dir=0;last_dir<5;++last_dir){
        int q=val+5*(last_dir==d);
        if(q>cost[v][last_dir])cost[v][last_dir]=q,best[v][last_dir]=d;
       }
      }
     }
    }
    int v=r.p.stops[leg],d0=4;
    for(int i=start;i<last;++i){
     int d=best[v][d0];assert(d>=0);
     out.pos[i]=v;out.dir[i]=d;v=r.to[v][d];d0=d;
    }
    assert(v==r.p.stops[leg+1]);
   };
   make(false);if(r.same(b.path,out,leg))make(true);
   assert(!r.same(b.path,out,leg));
 }
};
struct Signals{
 I plans=0,compiled=0,edits=0,inc=0,initial=0,final=0,baseC=0,baseQ=0,baseR=0,drop=0,cross=0,nHot=0;
 I samples=0,good=0,compound=0,strict=0,flex=0,pressure=0;
 void print()const{
  cerr<<"JOINT "<<plans<<' '<<compiled<<' '<<edits<<' '<<inc<<' '<<initial<<' '<<final<<' '
      <<baseC<<' '<<baseQ<<' '<<baseR<<' '<<drop<<' '<<cross<<' '<<nHot<<' '<<samples<<' '<<good<<' '
      <<compound<<' '<<strict<<' '<<flex<<' '<<pressure<<'\n';
 }
};
struct Candidates{
 Path solo,multi,unknown;
 Candidates(const Readout& b,const Tape& k,Scratch& dp,int id,int mode):solo(b.path),multi(b.path),unknown(b.path){
   KeyGrid sharing(b);vector<int> gg=k.f.leg;
   if(id&1)reverse(gg.begin(),gg.end());
   for(int l:gg){
     dp.change(b,k,l,id,0,sharing,unknown);
     dp.change(b,k,l,id,1,sharing,solo);
   }
   multi=solo;
   if(mode) {
    for(int l:gg)sharing.add(multi,b.r,l,1);
    for(int l:gg){
     sharing.add(multi,b.r,l,-1);dp.change(b,k,l,id,2,sharing,multi);sharing.add(multi,b.r,l,1);
    }
   }
 }
};
static Program compileOn(Problem& p,Road056& rd,WildCompile& w,const Path& x,int q,int style=2) {
 p.positions=x.pos;p.dirs=x.dir;
 rd.fixed=&x.pos;
 Program y=w.compile(p,q,style,&rd);
 rd.fixed=nullptr;
 assert(x.pos==p.positions&&x.dir==p.dirs);
 return y;
}
static pair<int,int> key(const Program& a){return {a.cost(),a.rules.size()};}
static void keep(Program& h,Program t,Signals& z){
 if(t.cost()<h.cost()){h=move(t);++z.inc;}
}
static void apply(Problem& p,Program& incumbent,const vector<vector<int>>& dist,int qmax,
                  Clock::time_point cap,int mode,WildCompile& w,Road056& road) {
 // 1 shadow; 2 same-count singleton; 3 independent simultaneous arm;
 // 4 pressure + cell sharing; 5 pressure-only simultaneous arm.
 const Program anchor=incumbent;
 Signals z;z.initial=anchor.cost();z.baseC=anchor.C;z.baseQ=anchor.Q;z.baseR=anchor.rules.size();
 Route rt(p,road,dist);Readout b(rt,anchor);Scratch dp(rt.to.size());z.flex=b.flexibility;z.pressure=b.pool.size();
 int serial=0;
 for(int i=0;Clock::now()<cap&&!b.pool.empty();++i){
  int id=serial++;
  Tape k(b,b.draw(i));if(k.f.leg.empty())break;
  Candidates cand(b,k,dp,id,mode==1||mode==4);
  ++z.plans;z.drop+=k.drop;z.cross+=k.cross;z.nHot+=k.f.leg.size();
  int m=k.f.leg.size();
  for(int j=0;j<m&&Clock::now()<cap;++j){
   static constexpr int near[]={0,-1,1,-2,2,-3,3,-4,4};
   int q=anchor.Q+near[(i+j)%9];if(q<1||q>qmax)continue;
   Path chosen=b.path;
   if(mode==2){rt.copy_leg(chosen,cand.solo,k.f.leg[j]);++z.edits;}
   if(mode>=3&&j==i%m){
      chosen=mode==3?cand.unknown:mode==4?cand.multi:cand.solo;
      z.edits+=k.f.leg.size();
   }
   // Same tape, Q and compiler calls as singleton/compound in fixed-work
   // instrumentation, but preserve the exact incumbent in the time shadow.
   Program x=compileOn(p,road,w,chosen,q);
   ++z.compiled;
   if(mode!=1)keep(incumbent,move(x),z);
  }
 }
 z.final=incumbent.cost();z.print();
}
}

namespace joint56 {
static Program revised(Problem& p,Road056& rd,WildCompile& w,const Path& x,int q,
                       const vector<char>& pin,int cap=INT_MAX,int guard=0) {
 p.positions=x.pos;p.dirs=x.dir;
 rd.fixed=&x.pos;rd.pin=&pin;
 Program y=w.compile(p,q,2,&rd,cap,guard);
 rd.fixed=nullptr;rd.pin=nullptr;return y;
}
static void adapt(Problem& p,Program& incumbent,const vector<vector<int>>& dist,int qmax,
                  Clock::time_point until,int mode,WildCompile& w,Road056& road) {
 // 0 old reroute from exact same tape/Q (no extra construction), 1 shadow,
 // 2 individual pins, 3 shared pins, 4 shared pins+capacity, 5 no pins+capacity,
 // 6 shared pins+safe abort only, 7 no pins+safe abort, 8 independent pins.
 Program anchor=incumbent;
 Signals z;z.initial=anchor.cost();z.baseC=anchor.C;z.baseQ=anchor.Q;z.baseR=anchor.rules.size();
 Route rt(p,road,dist);Readout b(rt,anchor);Scratch dp(rt.to.size());z.flex=b.flexibility;z.pressure=b.pool.size();
 vector<char> none(p.k-1);
 I failed=0;int usedPri=0;
 for(int i=0;Clock::now()<until;++i){
  Tape k(b,b.draw(i));
  optional<Candidates> cand;
  if(!k.f.leg.empty()&&mode!=0&&mode!=5&&mode!=7&&mode!=9)
   cand.emplace(b,k,dp,i,mode!=8&&mode!=11&&mode!=13);
  ++z.plans;z.drop+=k.drop;z.cross+=k.cross;z.nHot+=k.f.leg.size();
  int m=max(1,int(k.f.leg.size()));
  Path baseRoute=b.path;
  if(i){
   p.reroute(dist,1275081+i,true);baseRoute={p.positions,p.dirs};
  }
  for(int j=0;j<m&&Clock::now()<until;++j){
   static constexpr int near[]={0,-1,1,-2,2,-3,3,-4,4};
   int q=anchor.Q+near[(i+j)%9];if(q<1||q>qmax||q>=incumbent.cost()-1)continue;
   Path chosen=baseRoute;auto locked=none;
   if(cand&&(mode==2||mode==12)){
    rt.copy_leg(chosen,cand->solo,k.f.leg[j]);++z.edits;locked[k.f.leg[j]]=1;
   }
   if(cand&&(mode==3||mode==4||mode==6||mode==8||mode==10||mode==11||mode==13)&&j==i%m){
      const Path& templ=mode==8||mode==11?cand->unknown:mode==13?cand->solo:cand->multi;
      for(int l:k.f.leg)rt.copy_leg(chosen,templ,l);
      z.edits+=k.f.leg.size();locked=k.chosen;
   }
   int cap=incumbent.cost()-q-1;
   // Pass 1 is pure early pruning on the unchanged compiler. Pass 2 may
   // select a different existing column if the preferred one was full.
   int guard=mode>=9?3:mode==4||mode==5?2:mode==6||mode==7?1:0;
   Program x=revised(p,road,w,chosen,q,locked,cap,guard);
   ++z.compiled;if(x.C>=INT_MAX/4){++failed;continue;}
   usedPri+=ranges::count(locked,1)>0;
   keep(incumbent,move(x),z);
  }
 }
 z.final=incumbent.cost();z.print();
 cerr<<"CAP "<<failed<<' '<<usedPri<<' '<<w.guard_redirect<<' '<<w.guard_visits<<'\n';
}
}

namespace stay56 {
using joint56::Path;
using joint56::mix;
struct Profile{
 const Problem& p;
 Path base;
 vector<int> q,c,rid,priority;
 vector<vector<int>> slot;
 int X=0;
 Profile(const Problem& pr,const Program& a):p(pr),slot(a.Q*4){
   X=exercised(p,a,false,&base.pos,&base.dir).length;
   vector<int> tab(a.C*a.Q,-1),load(a.Q),paint=a.initial;
   vector<array<int,4>> vfreq(p.adj.size());
   for(int i=0;i<int(a.rules.size());++i){
     auto r=a.rules[i];tab[r.c*a.Q+r.q]=i;++load[r.q];
   }
   int state=0;
   for(int i=0;i<X;++i){
     int v=base.pos[i],cl=paint[v],r=tab[cl*a.Q+state];assert(r>=0);
     q.push_back(state);c.push_back(cl);rid.push_back(r);
     assert(base.dir[i]>=0&&base.dir[i]<4);
     ++vfreq[v][base.dir[i]];slot[state*4+base.dir[i]].push_back(i);
     const auto s=a.rules[r];state=s.s;paint[v]=s.a;
   }
   for(int i=0;i<X;++i){
      int v=base.pos[i],d=base.dir[i];
      priority.push_back(3*min(vfreq[v][d],5)+min(4,load[q[i]])+int(i&&q[i]!=q[i-1])*2);
   }
 }
 int random(int serial)const{return mix(0x6da8ceac91574ee1ULL+serial)%X;}
 int draw(int serial)const{
  int best=random(serial);int val=-1;
  for(int k=0;k<4;++k){
    uint64_t seed=mix(0x7d530b95ULL+serial*4261ULL+k);
    int x=seed%X;int r=8*priority[x]+int(seed%19);
    if(r>val)val=r,best=x;
  }
  return best;
 }
 int partner(int i,int serial)const{
    const auto& v=slot[q[i]*4+base.dir[i]];
    if(v.size()<2)return -1;
    int best=-1, high=-1;
    for(int ii=0;ii<6;++ii){
      uint64_t seed=mix(0x91743e8ab8ULL+serial*71ULL+ii);
      int j=v[seed%v.size()];
      if(i==j)continue;
      int z=7*(c[i]!=c[j])+int(seed%13);
      if(z>high)high=z,best=j;
    }
    return best;
 }
 void seed(Problem& a,int i,int j=-1)const{
   assert(i>=0&&i<X&&j<X&&j!=i);
   a.positions.clear();a.dirs.clear();
   a.positions.reserve(X+2);a.dirs.reserve(X+2);
   for(int k=0;k<X;++k){
     if(k==i||k==j){a.positions.push_back(base.pos[k]);a.dirs.push_back(4);}
     a.positions.push_back(base.pos[k]);a.dirs.push_back(base.dir[k]);
   }
 }
 int vertex(int i)const{return i<X?base.pos[i]:p.stops.back();}
};
struct StayRoad{
 const Problem& p;const Profile& a;
 int lo=0,hi=-1;
 int loc(int t)const{return t<int(p.positions.size())?p.positions[t]:p.stops.back();}
 template<class F>void from(int i,int dest,F f)const{
  if(i<0)return;
  // Time i+1 is either at original index i+1 (no S yet) or i
  // (one S was consumed). The two positions are adjacent and distinct.
  int t=i+1,L=a.X;
  if(t<=L&&t<=hi&&dest==a.vertex(t))f(a.vertex(i),a.base.dir[i]);
  if(i<=L&&i>=lo&&dest==a.vertex(i)){
    if(i<=hi&&i<L)f(a.vertex(i),4);
    if(i>lo&&i>0)f(a.vertex(i-1),a.base.dir[i-1]);
  }
 }
};
struct Witness {int steps=-1,stays=0,unique=0;};
static Witness valid(const Problem& p,const Program& pr,const Profile& prof,int expected,int stopcount,bool geom){
 if(pr.C<=0||pr.Q<=0||expected>p.t||pr.rules.size()>size_t(p.t)||pr.initial.size()!=p.adj.size())return {};
 vector<int> tab(pr.C*pr.Q,-1);vector<char> used(pr.rules.size());
 for(int i=0;i<int(pr.rules.size());++i){
  auto r=pr.rules[i];
  if(r.c<0||r.c>=pr.C||r.q<0||r.q>=pr.Q||r.a<0||r.a>=pr.C||r.s<0||r.s>=pr.Q||r.d<0||r.d>4)return {};
  auto& x=tab[r.c*pr.Q+r.q];if(x>=0)return {};x=i;
 }
 vector<int> col=pr.initial;
 for(int x:col)if(x<0||x>=pr.C)return {};
 int state=0,v=p.stops[0],g=1,moves=0;
 Witness w;int delta[]={-p.n,p.n,-1,1};
 for(int i=0;i<expected&&g<p.k;++i){
  int id=tab[col[v]*pr.Q+state];if(id<0)return {};
  auto r=pr.rules[id];col[v]=r.a;state=r.s;
  if(r.d==4){
     ++w.stays;if(!used[id])used[id]=1,++w.unique;
  }else{
     if(geom&&(moves>=prof.X||v!=prof.base.pos[moves]||r.d!=prof.base.dir[moves]))return {};
     const int u=v+delta[r.d];if(find(p.adj[v].begin(),p.adj[v].end(),u)==p.adj[v].end())return {};
     v=u;++moves;
  }
  if(v==p.stops[g])++g;
  if(g==p.k){
   if(i+1!=expected||moves!=prof.X||w.stays!=stopcount)return {};
   w.steps=i+1;return w;
  }
 }
 return {};
}
struct Stats{
 int in=0,out=0,X=0,len=0,spare=0,count=0,tryS=0,tryTwo=0,capFail=0,improve=0,acceptS=0,accept2=0,acceptShared=0,
     bestS=0,uniqueS=0,baseM=0,finalM=0,bad=0,nearquota=0;
 void log(int mode)const{
  cerr<<"STAY "<<mode<<' '<<in<<' '<<out<<' '<<X<<' '<<len<<' '<<spare<<' '<<count<<' '<<tryS<<' '<<tryTwo<<' '
   <<capFail<<' '<<improve<<' '<<acceptS<<' '<<accept2<<' '<<acceptShared<<' '<<bestS<<' '<<uniqueS<<' '
   <<baseM<<' '<<finalM<<' '<<bad<<' '<<nearquota<<'\n';
 }
};
static void apply(Problem& p,Program& best,const vector<vector<int>>& dist,Road056& core,WildCompile& w,int qmax,
                  Clock::time_point until,int mode){
 // 1 more shortest, 2 random fixed S, 3 pressure fixed S, 4 window S,
 // 5 two fixed contextual S, 6 shadow of 4, 7 shortest-failure S rescue.
 if(Clock::now()>=until)return;
 Program anchor=best;
 Profile prof(p,anchor);StayRoad road{p,prof};
 Stats t;t.in=best.cost();t.X=t.len=prof.X;t.spare=p.t-prof.X;t.baseM=best.rules.size();
 const auto safeQ=[&](int i){
   static constexpr int jump[]={0,-1,1,-2,2,-3,3,-4,4};
   return anchor.Q+jump[i%9];
 };
 auto take=[&](Program x,int stops){
   ++t.count;
   if(x.C>=INT_MAX/4){++t.capFail;return;}
   if(x.cost()>=best.cost())return;
   auto cert=valid(p,x,prof,prof.X+stops,stops,stops>0);
   if(cert.steps<0){++t.bad;return;}
   ++t.improve;t.acceptS+=stops>0;t.accept2+=stops>1;t.acceptShared+=stops>1&&cert.unique==1;
   t.len=cert.steps;t.bestS=cert.stays;t.uniqueS=cert.unique;best=move(x);
 };
 for(int i=0;Clock::now()<until;++i){
  int q=safeQ(i);
  if(q<1||q>qmax||q+1>=best.cost())continue;
  bool old=mode==1||mode==7||t.spare<1;
  if(old){
    if(i==0){p.positions=prof.base.pos;p.dirs=prof.base.dir;}
    else p.reroute(dist,2446712+i,true);
    Program z=w.compile(p,q,2,&core,best.cost()-q-1,3);
    int failure=w.stay_failure;
    take(move(z),0);
    if(mode!=7||failure<0||t.spare<1||Clock::now()>=until)continue;
    ++t.nearquota;
    const int pos=clamp(failure,0,prof.X-1);road.lo=max(0,pos-4);road.hi=min(prof.X-1,pos+4);
    prof.seed(p,pos);
    ++t.tryS;
    auto zz=w.compile<StayRoad,5>(p,q,2,&road,best.cost()-q-1,3);
    take(move(zz),1);
    continue;
  }
  int pos=mode==2?prof.random(i):prof.draw(i), other=-1;
  if(mode==5&&t.spare>=2)other=prof.partner(pos,i);
  prof.seed(p,pos,other);++t.tryS;t.tryTwo+=other>=0;
  const int cnt=1+(other>=0);
  Program z;
  if(mode==4||mode==6){
     road.lo=max(0,pos-4);road.hi=min(prof.X-1,pos+4);
     z=w.compile<StayRoad,5>(p,q,2,&road,best.cost()-q-1,3);
  }else z=w.compile<Road056,5>(p,q,2,nullptr,best.cost()-q-1,3);
  take(move(z),cnt);
 }
 t.out=best.cost();t.finalM=best.rules.size();t.log(mode);
 if(mode==6)best=move(anchor);
}
}

static int solve056(Clock::time_point begin) {
    ios::sync_with_stdio(false);cin.tie(nullptr);
    Problem p;p.read();
    const int len=p.positions.size(),qmax=min(len,2+int(2*sqrt(double(len))));
    const auto hard=begin+chrono::milliseconds(1350);
    FlatCompile work(len);
    auto best=work.compile(p,1,0);
    auto compile_keep=[&](Program& dst,int q,int mode){
        auto t=work.compile(p,q,mode);
        if(t.cost()<dst.cost())dst=move(t);
    };
    for(int q=2;q<=qmax&&q+1<best.cost()&&Clock::now()<hard;++q)
        for(int m=0;m<2;++m)compile_keep(best,q,m);
    const int scheduled=best.cost();
    for(int q=2;q<=qmax&&q+1<best.cost()&&Clock::now()<hard;++q)
        for(int m=2;m<4;++m)compile_keep(best,q,m);
    vector<vector<int>> dist;
    for(int i=1;i<p.k;++i)dist.push_back(graph_bfs(p.adj,p.stops[i]).distance);
    const int anchor=best.Q;
    auto route=[&](int id,Program& dst,Clock::time_point cap){
        p.reroute(dist,id,true);
        assert(int(p.positions.size())==len);
        for(int dq=-6;dq<=6&&Clock::now()<cap;dq+=2){
            const int q=anchor+dq;
            if(q>1&&q<=qmax)for(int mode=2;mode<4;++mode)compile_keep(dst,q,mode);
        }
    };
    for(int a=0;a<5&&Clock::now()<hard;++a)route(a,best,hard);
    const auto frozen=best;
    Stats056 z;
    z.warm_trace=exercised(p,frozen,false).digest;
    const auto start_extra=Clock::now();
    const auto deadline=AHC056_MODE<0?start_extra:min(hard,start_extra+chrono::milliseconds(AHC056_EXTRA_MS));
    auto retain=[&](Program other){if(other.cost()<best.cost())best=move(other);};
    auto predictive_fixed=[&](Clock::time_point cap){
        vector<int> pos,d;
        exercised(p,frozen,false,&pos,&d);
        p.positions.swap(pos);p.dirs.swap(d);
        // Try the same route, first near the previous best Q. Preserve stage
        // budget and check move trace equality whenever preserving this arm.
        vector<char> did(qmax+1);
        for(int delta=0;delta<=qmax&&Clock::now()<cap;++delta)
            for(int q:{frozen.Q-delta,frozen.Q+delta}){
                if(q<2||q>qmax||did[q]||Clock::now()>=cap)continue;
                did[q]=1;
                for(int m=4;m<6;++m){compile_keep(best,q,m);++z.compiled;}
            }
    };
    if(AHC056_MODE==4) {
        predictive_fixed(deadline);
    } else if(AHC056_MODE==1||AHC056_MODE==2) {
        // Each pass reruns the same frozen trace from the same rule table.
        for(int order=0;order<12&&Clock::now()<deadline;++order)
            retain(fixed_sweep(p,frozen,AHC056_MODE==1,order,120000,deadline,z));
    } else {
        if(AHC056_MODE==5&&Clock::now()<deadline)predictive_fixed(min(deadline,Clock::now()+chrono::milliseconds(10)));
        if(AHC056_MODE==3&&Clock::now()<deadline)
            retain(fixed_sweep(p,frozen,false,0,120000,
                                min(deadline,Clock::now()+chrono::milliseconds(10)),z));
        for(int id=5;id<1000000&&Clock::now()<deadline;++id){
            Program arm;
            arm.C=INT_MAX/4;
            p.reroute(dist,id,true);assert(int(p.positions.size())==len);
            ++z.route;
            for(int dq=-6;dq<=6&&Clock::now()<deadline;dq+=2){
                const int q=anchor+dq;
                if(q>1&&q<=qmax)for(int m=0;m<2;++m) {
                    // Same number of compiler variants per tie; replace the
                    // state-preserving heuristic in the predictive arm.
                    const int v=m==0?2:(AHC056_MODE==5?4:3);
                    compile_keep(arm,q,v);++z.compiled;
                }
            }
            if(arm.C>=INT_MAX/4)continue;
            if(AHC056_MODE==3&&arm.cost()<=best.cost()+6&&Clock::now()<deadline) {
                const auto t=min(deadline,Clock::now()+chrono::milliseconds(4));
                auto merged=fixed_sweep(p,arm,false,id%4,120000,t,z);
                retain(move(merged));
            }
            retain(move(arm));
        }
    }
    if constexpr(WILD_ROUTE_CONTROL){
        const auto cap=min(begin+chrono::milliseconds(1660),Clock::now()+chrono::milliseconds(WILD_MS));
        vector<int> pos,d;exercised(p,best,false,&pos,&d);p.positions.swap(pos);p.dirs.swap(d);
        const int middle=best.Q;
        auto try_on=[&](int q,int mode){
            if(q<2||q>qmax||q+1>=best.cost()||Clock::now()>=cap)return;
            compile_keep(best,q,mode);
        };
        for(int off=0;off<qmax&&Clock::now()<cap;++off){
            for(int q:{middle-off,middle+off}) {try_on(q,4);try_on(q,5);}
        }
        for(int r=0;Clock::now()<cap;++r){
            p.reroute(dist,800000+r,true);
            for(int off:{0,-1,1,-2,2,-3,3,-4,4}){try_on(middle+off,4);try_on(middle+off,5);}
        }
    }else if constexpr(WILD_STYLE>=0) {
        const auto cap=min(begin+chrono::milliseconds(1660),Clock::now()+chrono::milliseconds(WILD_MS));
        const int old=best.cost(),mid=best.Q;
        vector<int> a,b;exercised(p,best,false,&a,&b);p.positions.swap(a);p.dirs.swap(b);
        WildCompile w(p.t);Road056 road(p);
        auto cand=[&](int q) {
            if(q<2||q>qmax||q+1>=best.cost()||Clock::now()>=cap)return;
            retain(w.compile(p,q,WILD_STYLE,&road));
        };
        for(int j=0;j<16&&Clock::now()<cap;++j){cand(mid+j);if(j)cand(mid-j);}
        if constexpr(!WILD_FIXED)for(int r=0;Clock::now()<cap;++r){
            p.reroute(dist,873029+r,true);
            for(int off:{0,-1,1,-2,2,-3,3,-5,5})cand(mid+off);
        }
        joint56::adapt(p,best,dist,qmax,min(begin+chrono::milliseconds(1740),Clock::now()+chrono::milliseconds(80)),9,w,road);
        if(AHC056_TRACE)cerr<<"WILD "<<old<<' '<<best.cost()<<' '<<w.attempts<<' '<<w.entries<<' '
            <<w.unobserved<<' '<<w.reused<<' '<<w.bound<<' '<<w.checks<<' '<<w.nodes<<' '<<w.rescue<<'\n';
        if(AHC056_TRACE)cerr<<"ROAD "<<w.route_delta<<char(32)<<w.used_depth<<char(10);
        exercised(p,best,false);
    }
    if(AHC056_TRACE){
        auto f=exercised(p,best,false);z.final_trace=f.digest;
        cerr<<"Q "<<scheduled<<' '<<frozen.cost()<<' '<<best.cost()<<' '<<len<<' '
            <<z.route<<' '<<z.compiled<<' '<<z.active_drop<<' '<<z.candidates<<' '<<z.accepted<<' '
            <<z.forced_accepted<<' '<<z.extra_unions<<' '<<z.conflicts<<' '<<z.sweeps<<' '<<z.scans<<' '
            <<z.warm_trace<<' '<<z.final_trace<<'\n';
    }
    p.print(best);
    return 0;
}

}
static bool sameProg(const Program& a,const Program& b){
 if(a.C!=b.C||a.Q!=b.Q||a.initial!=b.initial||a.rules.size()!=b.rules.size())return false;
 for(int i=0;i<int(a.rules.size());++i){
   auto r=a.rules[i],s=b.rules[i];
   if(tie(r.c,r.q,r.a,r.s,r.d)!=tie(s.c,s.q,s.a,s.s,s.d))return false;
 }
 return true;
}
int main(){
 using namespace stay56;
 mt19937 r(823873);
 int equality=0,one=0,two=0,shared=0,checks=0;
 for(int z=0;z<100;++z){
  Problem p;p.n=2+r()%6;int n=p.n*p.n;p.adj.resize(n);
  auto edge=[&](int a,int b){p.adj[a].push_back(b);p.adj[b].push_back(a);};
  for(int i=0;i<n;++i){
   if(i%p.n+1<p.n)edge(i,i+1);
   if(i+p.n<n&&(i%p.n==0||r()%3>0))edge(i,i+p.n);
  }
  vector<int> ids(n);iota(ids.begin(),ids.end(),0);shuffle(ids.begin(),ids.end(),r);p.k=min(n,6+int(r()%12));p.stops.assign(ids.begin(),ids.begin()+p.k);
  for(int j=0;j<p.k-1;++j){
   auto v=graph_bfs(p.adj,p.stops[j]).path_to(p.stops[j+1]);
   for(int i=0;i+1<int(v.size());++i){
    p.positions.push_back(v[i]);int d=v[i+1]-v[i];p.dirs.push_back(d==-p.n?0:d==p.n?1:d==-1?2:3);
   }
  }
  p.t=int(p.positions.size())+4;
  Road056 core(p);FlatCompile f(p.t);auto ref=f.compile(p,2,4);Profile a(p,ref);WildCompile w(p.t);StayRoad road{p,a};
  for(int k=0;k<8;++k){
   int q=1+r()%min(9,a.X),selected=r()%a.X;
   p.positions=a.base.pos;p.dirs=a.base.dir;
   Program v=w.compile<Road056,4>(p,q,2,nullptr),u=w.compile<Road056,5>(p,q,2,nullptr);
   assert(sameProg(v,u));++equality;
   assert(valid(p,v,a,a.X,0,true).steps==a.X);
   road.lo=max(0,selected-3);road.hi=min(a.X-1,selected+3);
   vector<set<pair<int,int>>> expected((a.X+1)*n);
   for(int t=road.lo;t<=road.hi;++t){
    a.seed(p,t);
    for(int i=0;i<=a.X;++i){
      int to=i+1<=a.X?p.positions[i+1]:p.stops.back();
      expected[i*n+to].insert({p.positions[i],p.dirs[i]});
    }
   }
   for(int i=0;i<=a.X;++i)for(int to=0;to<n;++to){
     set<pair<int,int>> got;
     road.from(i,to,[&](int v,int d){got.insert({v,d});});
     assert(got==expected[i*n+to]);++checks;
   }
   a.seed(p,selected);auto b=w.compile<StayRoad,5>(p,q,2,&road);
   auto c=valid(p,b,a,a.X+1,1,true);assert(c.steps==a.X+1&&c.unique==1);++one;
   if(a.X>=2){
    int j=a.partner(selected,k);
    if(j<0)j=(selected+1)%a.X;
    a.seed(p,selected,j);auto f0=w.compile<Road056,5>(p,q,2,nullptr);
    auto f1=valid(p,f0,a,a.X+2,2,true);assert(f1.steps==a.X+2&&f1.unique>=1&&f1.unique<=2);
    ++two;shared+=f1.unique==1;
   }
  }
 }
 assert(checks>10000&&equality==800&&one==800&&two==800);
 cout<<checks<<" exact window predecessors, "<<equality<<" no-stop direction-table identities, "
    <<one<<" one-stop / "<<two<<" two-stop trace replays, "<<shared<<" synthetic shared S-rule executions\n";
}
