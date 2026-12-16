#define GAP56_ACTIVE -1
#define GAP56_PERIOD 4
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
constexpr char letters[]="UDLR";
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

struct ReuseProbe056 {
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
        const auto v=p.positions[i],d=p.dirs[i],color=a.initial[v],f=state*4+d;
        if(color>=0){
            uint64_t key=(uint64_t(color)*Q+state)*4+d;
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
    const Road056* road=nullptr;
    int seek(int i,int dest,int state,int depth){
        if(depth<=0||i<0||left<=0)return 0;
        int best=0;
        road->from(i,dest,[&](int v,int d){
            if(left<=0||best==depth)return;
            --left;++nodes;
            const int color=a.initial[v],f=state*4+d;
            if(color>=0){
                const auto key=(uint64_t(color)*Q+state)*4+d;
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

#ifndef GAP56_ACTIVE
#define GAP56_ACTIVE 0
#endif
#ifndef GAP56_PERIOD
#define GAP56_PERIOD 4
#endif
#ifndef GAP56_DEPTH
#define GAP56_DEPTH 5
#endif
#ifndef GAP56_ZERO
#define GAP56_ZERO 40
#endif
#ifndef GAP56_NODES
#define GAP56_NODES 40
#endif
#ifndef GAP56_STATES
#define GAP56_STATES 3
#endif
#ifndef GAP56_SCORE
#define GAP56_SCORE 0
#endif
namespace gap56 {
struct Step {
    int pos=-1,dir=-1,id=-1,c=-1,q=-1,a=-1,s=-1;
};
struct Plan {
    array<Step,7> rows{};
    int n=0, gap=-1;
    int reuse()const{return n-int(gap>=0);}
};
struct Meter {
    long long calls=0, zero=0, plus=0, nodes0=0,nodes1=0, fresh=0,witness=0, better=0, takes=0,
        saves=0,slots=0,states=0,rollback=0;
    void print()const{
        cerr<<"GAP "<<calls<<' '<<zero<<' '<<plus<<' '<<nodes0<<' '<<nodes1
            <<' '<<fresh<<' '<<witness<<' '<<better<<' '<<takes<<' '<<saves<<' '
            <<slots<<' '<<states<<' '<<rollback<<'\n';
    }
};
struct Search {
    const Problem& p;
    Program& a;
    const Road056& road;
    const vector<int>& load;
    const FlatCompile& map;
    const vector<int>& head;
    const vector<int>& open;
    const vector<int>& list;
    Meter& meter;
    int Q;
    int budget=0,used=0,least=-1,palette=-1;
    bool preserve=false;
    Plan partial,best0,best1;
    array<pair<int,int>,7> binds{};
    int nbind=0;
    uint64_t key(int c,int q,int d)const{return (uint64_t(c)*Q+q)*4+d;}
    int required(int id)const{
        for(int k=nbind-1;k>=0;--k)if(binds[k].first==id)return binds[k].second;
        return a.rules[id].a;
    }
    int legal_existing(int color,int state,int d)const{
        const int f=state*4+d;
        if(color<0)return head[f];
        if(partial.gap>=0){
            const Step& t=partial.rows[partial.gap];
            // A known virtual output occupies this reverse slot exactly as
            // it would after insertion; don't bind a second owner or count
            // the fresh row as an existing hit.
            if(t.a==color&&t.s==state&&t.dir==d)return -2;
        }
        const int h=map.find(key(color,state,d));
        if(map.stamp[h]==map.epoch)return map.symbol[h];
        const int id=open[f];
        if(id<0)return -1;
        const int expected=required(id);
        return expected<0||expected==color?id:-1;
    }
    int candidates(int i,int pos,int needed,array<int,GAP56_STATES>& out){
        int n=0;
        auto offer=[&](int q){
            if(n==GAP56_STATES||q<0||load[q]>load[least]+2||(preserve&&load[q]>=palette))return;
            if(find(out.begin(),out.begin()+n,q)==out.begin()+n)out[n++]=q;
        };
        // Derive promising incoming states from a legal predecessor. For a
        // known required color this state is only offered by a compatible row
        // (or by a compatible still-unbound row), not an arbitrary color.
        road.from(i-1,pos,[&](int v,int d){
            int color=a.initial[v];
            if(color<0){
                for(int q=0;q<Q&&n+1<GAP56_STATES;++q)if(head[q*4+d]>=0)offer(q);
            }else{
                for(int q=0;q<Q&&n+1<GAP56_STATES;++q)
                    if(legal_existing(color,q,d)>=0)offer(q);
            }
        });
        offer(least);offer(needed);
        return n;
    }
    void note(){
        if(partial.gap<0){
            if(partial.n>best0.n)best0=partial;
        }else if(partial.n>=partial.gap+2){
            // Accept only a reused rule on each side. The current partial path
            // is a certificate, not a promise to find fresh work later.
            if(partial.n>best1.n||(partial.n==best1.n&&partial.gap>best1.gap))best1=partial;
        }
    }
    void dfs(int i,int dest,int state,bool allow){
        if(i<0||partial.n==GAP56_DEPTH||used>=budget)return;
        if(allow&&best1.n==GAP56_DEPTH)return;
        if(!allow&&best0.n==GAP56_DEPTH)return;
        // All branches share the same graph layer and exact suffix state.
        auto edge=[&](int v,int d){
            if(used>=budget||(allow?best1.n:best0.n)==GAP56_DEPTH)return;
            ++used;
            const int color=a.initial[v];
            const int id=legal_existing(color,state,d);
            auto old=[&](int j){
                if(used>=budget)return;
                ++used;
                const Rule r=a.rules[j];
                const int have=required(j);
                if(color>=0&&have>=0&&have!=color)return;
                const bool bind=color>=0&&have<0;
                if(bind)binds[nbind++]={j,color};
                a.initial[v]=r.c;
                const int saved=partial.n;
                partial.rows[partial.n++]={v,d,j,r.c,r.q,color,r.s};
                note();
                dfs(i-1,v,r.q,allow);
                partial.n=saved;
                a.initial[v]=color;
                if(bind)--nbind;
            };
            if(id>=0){
              if(color>=0)old(id);
              else for(int j=id,k=0;j>=0&&k++<PROBE_FAN&&used<budget;j=list[j]){
                 old(j);
                 if((allow?best1.n:best0.n)==GAP56_DEPTH)break;
              }
            }else if(id==-1&&allow&&partial.gap<0&&partial.n>0&&i>0&&partial.n+1<GAP56_DEPTH
                     &&used<budget){
                // Only bridge an unavailable reverse transition. A new input
                // color is the exact next free slot of the selected input state.
                if(least<0)least=int(min_element(load.begin(),load.end())-load.begin());
                array<int,GAP56_STATES> opts;const int n=candidates(i,v,state,opts);
                for(int k=0;k<n&&used<budget&&best1.n<GAP56_DEPTH;++k){
                    ++used;++meter.fresh;
                    const int q=opts[k],at=partial.n;
                    partial.gap=at;
                    partial.rows[partial.n++]={v,d,-1,load[q],q,color,state};
                    a.initial[v]=load[q];
                    dfs(i-1,v,q,true);
                    a.initial[v]=color;
                    partial.n=at;partial.gap=-1;
                }
            }
        };
        // The known parent edge is visited first, then all other edges in the
        // official shortest-DAG adjacency order under the same node ceiling.
        const int preferred=p.positions[i];
        road.from(i,dest,[&](int v,int d){if(v==preferred)edge(v,d);});
        road.from(i,dest,[&](int v,int d){if(v!=preferred)edge(v,d);});
    }
    Plan run(int i,int v,int s){
        static_assert(GAP56_DEPTH>=3&&GAP56_DEPTH<=7);
        ++meter.calls;
        partial={};best0={};best1={};nbind=0;least=-1;
        budget=GAP56_ZERO;used=0;
        dfs(i,v,s,false);
        meter.nodes0+=used;meter.zero+=best0.n;
        if(best0.n<1||best0.n>=GAP56_DEPTH-1||i<2)return {};
        if(preserve){palette=*max_element(load.begin(),load.end());if(palette==0)return {};}
        budget=GAP56_NODES;used=0;
        dfs(i,v,s,true);
        meter.nodes1+=used;meter.plus+=best1.n;
        assert(nbind==0&&partial.n==0&&partial.gap==-1);
        meter.rollback++;
        meter.witness+=best1.n>0;
        if(best1.reuse()<=best0.n)return {};
        ++meter.better;meter.saves+=best1.reuse()-best0.n;
        return best1;
    }
};
}

struct WildCompile {
    FlatCompile map;
    gap56::Meter gap;
    int64_t route_delta=0,used_depth=0,attempts=0,entries=0,unobserved=0,reused=0,bound=0,checks=0,nodes=0,rescue=0;
    explicit WildCompile(int m):map(m){}
    Program compile(Problem& p,int Q,int style,const Road056* road=nullptr,int gapmode=0){
        ++attempts;
        int len=p.positions.size(),n=p.n*p.n;
        Program a{1,Q,vector<int>(n,-1),{}};
        vector<int> load(Q),by_signature(Q*4,-1),open(Q*4,-1),h((len+1)*4,-1),
                    bound_next,all_next;
        bound_next.reserve(len);all_next.reserve(len);a.rules.reserve(len);
        ++map.epoch;
        if(!map.epoch){ranges::fill(map.stamp,0);++map.epoch;}
        auto key=[&](int c,int s,int d){return (uint64_t(c)*Q+s)*4+d;};
        auto set=[&](int id,int color){
            auto& r=a.rules[id];
            r.a=color;
            int f=r.s*4+r.d;
            assert(open[f]==id);
            open[f]=-1;
            int g=color*4+r.d;
            bound_next[id]=h[g];h[g]=id;
            auto k=key(color,r.s,r.d);
            int i=map.find(k);
            assert(map.stamp[i]!=map.epoch);
            map.stamp[i]=map.epoch;map.key[i]=k;map.symbol[i]=id;
        };
        auto existing=[&](int color,int state,int d){
            const int g=state*4+d;
            if(color<0)return by_signature[g]>=0;
            if(open[g]>=0&&style!=1)return true;
            return map.stamp[map.find(key(color,state,d))]==map.epoch;
        };
        auto previous_quality=[&](int i,int v,int before,int q,int c){
            if(i<=0||before==v)return 0;
            const int col=a.initial[before],dir=p.dirs[i-1],f=q*4+dir;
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
        ReuseProbe056 probe{p,a,map,by_signature,open,all_next,Q};
        probe.road=road;
        int next=0;
        for(int i=len-1;i>=0;--i){
            if(road&&gapmode&&i>=2&&i%GAP56_PERIOD==0){
                gap56::Search local{p,a,*road,load,map,by_signature,open,all_next,gap,Q};
                local.preserve=(gapmode==4);
                auto plan=local.run(i,road->loc(i+1),next);
                if((gapmode==2||gapmode==3||gapmode==4)&&plan.n>0){
                    assert(plan.gap>0&&plan.gap+1<plan.n);
                    ++gap.takes;
                    const int dest=road->loc(i+1);
                    int to=dest;
                    const int use=gapmode==3?1:plan.n;
                    for(int j=0;j<use;++j){
                        const auto st=plan.rows[j];
                        const int at=i-j, color=a.initial[st.pos],f=next*4+st.dir;
                        assert(st.s==next&&st.a==color);
                        assert(find(p.adj[to].begin(),p.adj[to].end(),st.pos)!=p.adj[to].end());
                        assert(road->dir(st.pos,to)==st.dir);
                        to=st.pos;
                        if(st.id<0){
                            assert(j==plan.gap&&st.c==load[st.q]);
                            const int id=a.rules.size();
                            ++load[st.q];++entries;++gap.slots;
                            a.rules.push_back({st.c,st.q,-1,next,st.dir});
                            all_next.push_back(by_signature[f]);by_signature[f]=id;
                            bound_next.push_back(-1);
                            if(color>=0){
                                const int hold=open[f];
                                open[f]=id;set(id,color);open[f]=hold;
                            }else if(open[f]<0)open[f]=id;
                        }else{
                            const Rule r=a.rules[st.id];
                            assert(r.s==next&&r.d==st.dir&&r.c==st.c&&r.q==st.q);
                            if(color>=0&&r.a<0){set(st.id,color);++bound;}
                            else assert(color<0||r.a==color);
                            ++reused;
                        }
                        route_delta+=p.positions[at]!=st.pos;
                        p.positions[at]=st.pos;p.dirs[at]=st.dir;
                        a.initial[st.pos]=st.c;next=st.q;
                    }
                    i-=use-1;
                    continue;
                }
            }

            if(road){
                const int dest=road->loc(i+1),old=p.positions[i];
                int nv=-1,nd=-1,bx=INT_MIN,bdepth=0;
                int least=-1;
                road->from(i,dest,[&](int v,int d){
                    const int color=a.initial[v],f=next*4+d;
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

            int v=p.positions[i],color=a.initial[v],d=p.dirs[i],f=next*4+d;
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
                        for(int q=0;q<Q;++q)if(by_signature[q*4+dir]>=0)visit_q(q);
                    }else{
                        for(int j=h[col*4+dir];j>=0;j=bound_next[j])visit_q(a.rules[j].s);
                        if(style!=1)for(int q=0;q<Q;++q)if(open[q*4+dir]>=0)visit_q(q);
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
namespace join56 {
struct Sample {
    vector<int> pos,q,next_goal,rule,color,last;
    int length=0;
};
struct Meter {
    long long eligible=0,trial=0,rejoined=0,full=0,better=0,examined=0,removed=0,changed=0;
    void print()const{
        cerr<<"JOIN "<<examined<<' '<<eligible<<' '<<trial<<' '<<rejoined<<' '
            <<full<<' '<<better<<' '<<removed<<' '<<changed<<'\n';
    }
};
struct Indices {
    vector<int> tab,first,last;
    explicit Indices(const Program& p):tab(p.C*p.Q,-1),first(p.rules.size(),INT_MAX),last(p.rules.size(),-1){
        for(int i=0;i<int(p.rules.size());++i){
            auto r=p.rules[i];
            assert(tab[r.c*p.Q+r.q]<0);
            tab[r.c*p.Q+r.q]=i;
        }
    }
};
int step(const Problem& p,int v,int d) {
    if(d==4)return v;
    const int s[]={-p.n,p.n,-1,1},u=v+s[d];
    return find(p.adj[v].begin(),p.adj[v].end(),u)==p.adj[v].end()?v:u;
}
Sample decode(const Problem& p,const Program& a,Indices& idx){
    Sample f;f.last.resize(p.n*p.n,-1);
    int v=p.stops[0],q=0,n=1;
    vector<int> board=a.initial;
    for(int i=0;i<p.t&&n<p.k;++i){
        const int id=idx.tab[board[v]*a.Q+q];assert(id>=0);
        const auto r=a.rules[id];
        f.rule.push_back(id);f.pos.push_back(v);f.q.push_back(q);f.next_goal.push_back(n);f.color.push_back(board[v]);
        f.last[v]=i;idx.first[id]=min(idx.first[id],i);idx.last[id]=i;
        q=r.s;board[v]=r.a;v=step(p,v,r.d);
        if(v==p.stops[n])++n;
    }
    assert(n==p.k);
    f.length=f.rule.size();f.pos.push_back(v);f.q.push_back(q);f.next_goal.push_back(n);
    return f;
}
Program compact(const Problem& p,const Program& a) {
    Indices ind(a);
    const Sample f=decode(p,a,ind);
    Program c=a;
    vector<uint8_t> paint(a.rules.size()),phase(a.rules.size());
    for(int j=0;j<f.length;++j){
        paint[f.rule[j]]|=f.last[f.pos[j]]>j;
        phase[f.rule[j]]|=j+1<f.length;
    }
    for(int id=0;id<int(a.rules.size());++id){
        if(!paint[id])c.rules[id].a=0;
        if(!phase[id])c.rules[id].s=0;
    }
    auto d=exercised(p,c,true);
    assert(d.length==f.length);
    return move(d.active);
}
struct Lift {
    const Problem& p;
    const Program& prog;
    const Sample& f;
    const Indices& idx;
    const vector<vector<int>>& dist;
    Meter& meter;
    vector<int>& board;
    const int l,r;
    array<pair<int,int>,12> expected{};
    int ne=0;
    Lift(const Problem& a,const Program& b,const Sample& c,const Indices& d,const vector<vector<int>>& ds,
         Meter& met,vector<int>& what,int j,int k):
         p(a),prog(b),f(c),idx(d),dist(ds),meter(met),board(what),l(j),r(k){
       assert(r-l<=12);
       for(int i=r-1;i>=l;--i){
          const int v=f.pos[i];
          if(find_if(expected.begin(),expected.begin()+ne,[&](auto x){return x.first==v;})==expected.begin()+ne)
            expected[ne++]={v,c.rule.empty()?-1:b.rules[c.rule[i]].a};
       }
    }
    int want(int v)const{
        for(int j=0;j<ne;++j)if(expected[j].first==v)return expected[j].second;
        return board[v];
    }
    bool can_step(int v,int u,int goal)const{
        if(goal>=p.k||v==u)return false;
        const auto& d=dist[goal-1];
        return d[u]+1==d[v];
    }
    bool matches(int id,Rule alt){
        ++meter.trial;
        int v=f.pos[l],q=f.q[l],n=f.next_goal[l],nu=0;
        array<pair<int,int>,12> undo{};
        bool ok=false;
        array<int,12> extra_v{},extra_color{};
        int extra=0;
        for(int i=l;i<r;++i){
            const int x=idx.tab[board[v]*prog.Q+q];
            if(x<0||n==p.k)goto done;
            const Rule got=x==id?alt:prog.rules[x];
            if(f.last[v]>=r&&find(extra_v.begin(),extra_v.begin()+extra,v)==extra_v.begin()+extra){
                extra_v[extra]=v;extra_color[extra++]=want(v);
            }
            undo[nu++]={v,board[v]};board[v]=got.a;q=got.s;
            const int u=step(p,v,got.d);
            if(!can_step(v,u,n))goto done;
            v=u;if(v==p.stops[n])++n;
        }
        if(v!=f.pos[r]||n!=f.next_goal[r]||(r<f.length&&q!=f.q[r]))goto done;
        for(int k=0;k<ne;++k){
            const auto [v,w]=expected[k];if(f.last[v]>=r&&board[v]!=w)goto done;
        }
        for(int k=0;k<extra;++k)if(board[extra_v[k]]!=extra_color[k])goto done;
        ok=true;
        done:
        while(nu){auto [v,c]=undo[--nu];board[v]=c;}
        meter.rejoined+=ok;
        return ok;
    }
};
struct Uses {
    vector<int> c,q;
    int size()const{return int(count_if(c.begin(),c.end(),[](int t){return t>0;})+
                         count_if(q.begin(),q.end(),[](int t){return t>0;}));}
    int of(int kind,int label)const{return kind?q[label]:c[label];}
};
Uses active(const Problem& p,const Program& a){
    Indices idx(a);const Sample f=decode(p,a,idx);
    Uses out{vector<int>(a.C),vector<int>(a.Q)};
    vector<uint8_t> paint(a.rules.size()),phase(a.rules.size());
    for(int j=0;j<f.length;++j){
        const int id=f.rule[j];
        paint[id]|=f.last[f.pos[j]]>j;
        phase[id]|=j+1<f.length;
    }
    for(int j=0;j<int(a.rules.size());++j)if(idx.last[j]>=0){
        auto r=a.rules[j];
        ++out.c[r.c];++out.q[r.q];
        if(paint[j])++out.c[r.a];
        if(phase[j])++out.q[r.s];
    }
    return out;
}
struct Aim{
    int kind,label,upper,potential;
};
static optional<Program> once(const Problem& p,const Program& a,const vector<vector<int>>& dist,
                              Clock::time_point stop,Meter& meter,bool all=false,bool paintonly=false,const Aim* aim=nullptr){
    Indices idx(a);const Sample f=decode(p,a,idx);
    vector<int> board=a.initial;const int L=f.length;
    vector<int> firstC(a.C,INT_MAX),lastC(a.C,-1),firstQ(a.Q,INT_MAX),lastQ(a.Q,-1);
    auto mark=[&](int i,int x,vector<int>& start,vector<int>& end){start[x]=min(start[x],i);end[x]=i;};
    vector<int> seenWrite(a.rules.size(),0),seenFirst(a.rules.size(),INT_MAX),seenLast(a.rules.size(),-1);
    // A write's relevant reader can be after the proposed rejoin, even
    // though the rule that performs the write is inside the patch.
    for(int i=0;i<L;++i){
        const auto r=a.rules[f.rule[i]];
        mark(i,r.c,firstC,lastC);mark(i,r.q,firstQ,lastQ);
        if(f.last[f.pos[i]]>i){
            mark(i,r.a,firstC,lastC);
            ++seenWrite[f.rule[i]];seenFirst[f.rule[i]]=min(seenFirst[f.rule[i]],i);seenLast[f.rule[i]]=i;
        }
        if(i+1<L)mark(i,r.s,firstQ,lastQ);
    }
    for(int i=0;i+2<L;++i){
        if(Clock::now()>=stop)return nullopt;
        ++meter.examined;
        const int id=f.rule[i],v=f.pos[i],goal=f.next_goal[i];
        const Rule orig=a.rules[id];
        const bool regular=idx.first[id]==i&&idx.last[id]<i+9;
        const bool isolatedpaint=paintonly&&idx.first[id]==i&&seenWrite[id]&&seenFirst[id]==i&&seenLast[id]<i+9;
        if(regular||isolatedpaint){
            bool legal_fork=false;
            for(int u:p.adj[v])if(dist[goal-1][u]+1==dist[goal-1][v]&&u!=f.pos[i+1])legal_fork=true;
            if(legal_fork||isolatedpaint)for(int depth:{4,6,9}){
                const int end=min(i+depth,L);
                if(end-i<3)continue;
                const bool fork=regular&&idx.last[id]<end&&legal_fork;
                // The same physical key may be used after the patch (never before it), but
                // keeping direction/state means those visits are unchanged
                // when their writes are provably never read again.
                const bool paint=isolatedpaint&&seenLast[id]<end;
                if(!fork&&!paint)continue;
                bool hope=all;
                if(aim){
                    for(int h=i+1;h<end&&!hope;++h){
                        const int j=f.rule[h];
                        if(idx.first[j]<i||idx.last[j]>=end)continue;
                        const auto son=a.rules[j];
                        hope=aim->kind?(son.q==aim->label||son.s==aim->label)
                                      :(son.c==aim->label||son.a==aim->label);
                    }
                }else{
                    for(int q=1;q<a.Q&&!hope;++q)hope=firstQ[q]>=i&&lastQ[q]<end&&lastQ[q]>=0;
                    for(int c=1;c<a.C&&!hope;++c)hope=firstC[c]>=i&&lastC[c]<end&&lastC[c]>=0;
                }
                if(!hope)continue;
                ++meter.eligible;
                Lift s(p,a,f,idx,dist,meter,board,i,end);
                const int nc=s.want(v);
                array<int,4> colors{nc,orig.a,board[v],0};
                for(int d=0;d<4;++d){
                    const int u=step(p,v,d);
                    if((d!=orig.d&&!fork)||(d==orig.d&&!paint)||!s.can_step(v,u,goal))continue;
                    for(int q=0;q<a.Q;++q){
                        if(Clock::now()>=stop)return nullopt;
                        if(d==orig.d&&q!=orig.s)continue;
                        if(idx.tab[board[u]*a.Q+q]<0)continue;
                        for(int k=0;k<int(colors.size());++k){
                            if(find(colors.begin(),colors.begin()+k,colors[k])!=colors.begin()+k)continue;
                            if(d==orig.d&&colors[k]==orig.a)continue;
                            const Rule alt{orig.c,orig.q,colors[k],q,d};
                            if(!s.matches(id,alt))continue;
                            Program p2=a;p2.rules[id]=alt;
                            ++meter.full;
                            if(aim){
                                const Uses used=active(p,p2);
                                if(used.size()<=aim->upper&&used.of(aim->kind,aim->label)<aim->potential)
                                    return p2;
                                continue;
                            }
                            auto done=compact(p,p2);
                            auto check=exercised(p,done,false);
                            assert(check.length==L);
                            if(done.cost()<a.cost()){
                                ++meter.better;meter.changed+=a.cost()-done.cost();
                                return done;
                            }
                        }
                    }
                }
            }
        }
        board[v]=orig.a;
    }
    return nullopt;
}
void deplete(const Problem& p,Program& a,const vector<vector<int>>& dist,Clock::time_point end){
    Meter m;
    const int old=a.cost();
    auto start=compact(p,a);
    m.removed=old-start.cost();
    a=move(start);
    int accepted=0,retained=0,attempts=0;
    while(Clock::now()<end&&attempts<8){
        const auto base=active(p,a);
        vector<pair<int,int>> targets;
        for(int c=1;c<a.C;++c)if(base.c[c]>0)targets.emplace_back(2*base.c[c],c+1);
        for(int q=1;q<a.Q;++q)if(base.q[q]>0)targets.emplace_back(2*base.q[q]+1,-q-1);
        sort(targets.begin(),targets.end());
        if(attempts>=int(targets.size()))break;
        const int id=targets[attempts++].second,kind=id<0,label=abs(id)-1;
        Aim aim{kind,label,base.size(),base.of(kind,label)};
        auto copy=a;
        const auto slice=min(end,Clock::now()+chrono::milliseconds(14));
        while(Clock::now()<slice){
            auto b=once(p,copy,dist,slice,m,false,true,&aim);
            if(!b)break;
            auto us=active(p,*b);
            assert(us.of(kind,label)<aim.potential&&us.size()<=aim.upper);
            copy=move(*b);aim.potential=us.of(kind,label);
            ++accepted;
            if(aim.potential==0){
                auto z=compact(p,copy);
                if(z.cost()<a.cost()){
                    assert(exercised(p,z,false).length==exercised(p,a,false).length);
                    m.changed+=a.cost()-z.cost();++m.better;
                    a=move(z);attempts=0;++retained;
                }
                break;
            }
        }
    }
    if(AHC056_TRACE){
        cerr<<"JOINC "<<old<<' '<<a.cost()<<'\n';
        cerr<<"DEPLETE "<<accepted<<' '<<retained<<' '<<attempts<<'\n';m.print();
    }
}
void repair(const Problem& p,Program& a,const vector<vector<int>>& dist,Clock::time_point stop,int apply){
    Meter m;
    if(Clock::now()>=stop)return;
    const int old=a.cost();
    auto b=compact(p,a);
    m.removed=old-b.cost();
    assert(b.cost()<=old);
    a=move(b);
    if(apply)while(Clock::now()<stop){
        auto w=once(p,a,dist,stop,m,false,apply==2);
        if(!w)break;
        a=move(*w);
    }
    if(AHC056_TRACE){cerr<<"JOINC "<<old<<' '<<a.cost()<<'\n';m.print();}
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
        if constexpr(GAP56_ACTIVE>=0) {
            const auto trailing=min(begin+chrono::milliseconds(1740),Clock::now()+chrono::milliseconds(80));
            const int trailing_base=best.cost(), near=best.Q;
            auto before=w.attempts;
            vector<int> xs,ds1;
            exercised(p,best,false,&xs,&ds1);p.positions.swap(xs);p.dirs.swap(ds1);
            auto test=[&](int q){
                if(q<2||q>qmax||q+1>=best.cost()||Clock::now()>=trailing)return;
                retain(w.compile(p,q,WILD_STYLE,&road,GAP56_ACTIVE));
            };
            for(int off:{0,-1,1,-2,2,-3,3,-5,5})test(near+off);
            for(int r=0;Clock::now()<trailing;++r){
                p.reroute(dist,1020838+r,true);
                for(int off:{0,-1,1,-2,2,-3,3,-5,5})test(near+off);
            }
            if(AHC056_TRACE){
                cerr<<"TRAIL "<<trailing_base<<' '<<best.cost()<<' '<<w.attempts-before<<'\n';
                w.gap.print();
            }
        }

        if(AHC056_TRACE)cerr<<"WILD "<<old<<' '<<best.cost()<<' '<<w.attempts<<' '<<w.entries<<' '
            <<w.unobserved<<' '<<w.reused<<' '<<w.bound<<' '<<w.checks<<' '<<w.nodes<<' '<<w.rescue<<'\n';
        if(AHC056_TRACE)cerr<<"ROAD "<<w.route_delta<<char(32)<<w.used_depth<<char(10);
        exercised(p,best,false);
    }
    join56::repair(p,best,dist,min(Clock::now()+chrono::milliseconds(80),begin+chrono::milliseconds(1740)),0);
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
int main(){
    auto grid=[](int n){
      Problem p;p.n=n;p.t=0;p.adj.resize(n*n);
      for(int i=0;i<n*n;++i){
         auto a=[&](int j){p.adj[i].push_back(j);p.adj[j].push_back(i);};
         if(i/n)a(i-n);if(i%n)a(i-1);
      }
      return p;
    };
    {
      auto p=grid(3);p.k=3;p.t=3;p.stops={0,4,5};p.positions={0,1,4};p.dirs={3,1,3};
      Program q{3,2,vector<int>(9,2),{{0,0,0,1,3},{1,1,0,0,1},{2,0,2,0,3}}};
      q.initial[0]=0;q.initial[1]=1;
      vector<vector<int>> dist;
      for(int z:{4,5})dist.push_back(graph_bfs(p.adj,z).distance);
      join56::Meter m;
      auto c=join56::once(p,q,dist,Clock::now()+chrono::seconds(1),m);
      assert(c&&c->cost()==3&&m.better==1&&m.rejoined>=1);
      auto z=exercised(p,*c,false);
      assert(z.length==3&&z.digest!=exercised(p,q,false).digest);
      join56::Indices idx(q);auto f=join56::decode(p,q,idx);auto a=q.initial;
      join56::Lift x(p,q,f,idx,dist,m,a,0,2);
      assert(x.matches(0,{0,0,0,0,1})&&a==q.initial);
    }
    mt19937 rn(1454602);
    int count=0,agree=0,oldm=0;
    for(int it=0;it<240;++it){
        auto p=grid(4+rn()%3);
        int n=p.n*p.n;
        vector<int> g(n);iota(g.begin(),g.end(),0);shuffle(g.begin(),g.end(),rn);
        p.k=8+rn()%min(n-7,10);p.stops.assign(g.begin(),g.begin()+p.k);
        vector<vector<int>> dist;
        for(int j=1;j<p.k;++j){dist.push_back(graph_bfs(p.adj,p.stops[j]).distance);p.t+=dist.back()[p.stops[j-1]];}
        p.reroute(dist,405+it,true);Road056 road(p);WildCompile w(p.t);
        auto a=w.compile(p,2+rn()%4,WILD_STYLE,&road);
        auto b=join56::compact(p,a);
        assert(exercised(p,b,false).digest==exercised(p,a,false).digest);
        oldm+=a.cost()-b.cost();
        join56::Indices idx(b);const auto f=join56::decode(p,b,idx);
        auto board=b.initial;
        for(int i=0;i+2<f.length;++i){
            const int id=f.rule[i],r=min(i+5,f.length);
            const auto base=b.rules[id];
            if(idx.first[id]==i&&idx.last[id]<r){
                join56::Meter m;join56::Lift x(p,b,f,idx,dist,m,board,i,r);
                for(int j=0;j<18;++j){
                    auto alt=base;
                    if(j){
                        alt.a=rn()%b.C;alt.s=rn()%b.Q;alt.d=rn()%4;
                    }
                    auto initial=board;
                    const bool ok=x.matches(id,alt);
                    assert(initial==board);++count;
                    if(!ok)continue;
                    auto z=b;z.rules[id]=alt;
                    const auto r0=exercised(p,z,false);assert(r0.length==f.length);
                    join56::Indices ix(z);const auto h=join56::decode(p,z,ix);
                    for(int l=0;l<i;++l)assert(f.pos[l]==h.pos[l]&&f.q[l]==h.q[l]&&f.color[l]==h.color[l]);
                    for(int l=r;l<f.length;++l)assert(f.pos[l]==h.pos[l]&&f.q[l]==h.q[l]&&f.color[l]==h.color[l]);
                    ++agree;
                }
            }
            board[f.pos[i]]=base.a;
        }
    }
    cout<<"240 random robots, "<<count<<" candidate patches, "<<agree<<" exact rejoins independently replayed, "<<oldm<<" labels dropped by pure normalization\n";
}
