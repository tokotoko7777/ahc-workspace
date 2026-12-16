#define AHC056_TRACE 1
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
#define WILD_MS 165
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
    int fresh(int i,int q,int c){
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
    int64_t attempts=0,entries=0,unobserved=0,reused=0,bound=0,checks=0,nodes=0,rescue=0;
    explicit WildCompile(int m):map(m){}
    Program compile(const Problem& p,int Q,int style){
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
        int next=0;
        for(int i=len-1;i>=0;--i){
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
#ifndef CTX_MODE
#define CTX_MODE 0
#endif
#ifndef CTX_MS
#define CTX_MS 90
#endif
namespace ctx56 {
struct Rand {
    uint64_t x=0x34f23bdfa2f9d349ULL;
    uint32_t u(){x^=x<<7;x^=x>>9;return uint32_t(x);}
    int pick(int n){return (uint64_t(u())*unsigned(n))>>32;}
};
struct Foot {
    vector<int> pos,d,x,y,previous,next;
    int n=0;
};
Foot extract(const Problem& p,const Program& o){
    Foot a; a.n=p.n*p.n;
    vector<int> bank(o.C*o.Q,-1),last(a.n,-1),color=o.initial;
    for(int i=0;i<int(o.rules.size());++i){auto r=o.rules[i];bank[r.c*o.Q+r.q]=i;}
    int pos=p.stops[0],q=0,goal=1;
    for(int i=0;i<p.t&&goal<p.k;++i){
        int id=bank[color[pos]*o.Q+q];
        assert(id>=0);
        const auto& r=o.rules[id];a.pos.push_back(pos);a.d.push_back(r.d);a.x.push_back(q);a.y.push_back(color[pos]);
        a.next.push_back(-1);a.previous.push_back(last[pos]);
        if(last[pos]>=0)a.next[last[pos]]=i;last[pos]=i;
        q=r.s;color[pos]=r.a;
        if(r.d<4){
            int ds[]={-p.n,p.n,-1,1},nc=pos+ds[r.d];
            if(find(p.adj[pos].begin(),p.adj[pos].end(),nc)!=p.adj[pos].end())pos=nc;
        }
        if(pos==p.stops[goal])++goal;
    }
    assert(goal==p.k);
    return a;
}
struct Stats {
    int starts=0,greedy=0,steps=0,accept=0,pairs=0,pair_accept=0,win=0,varq=0,varc=0;
    long long best_penalty=LLONG_MAX;
    long long nodes=0;
    int lp=0,lc=0;long long initial=0;
    int exact_calls=0,exact_nodes=0,exact_dead=0,exact_bounded=0,exact_skip=0,group_tests=0,group_ok=0;
};
struct Graph {
    const Foot& f;
    int L,C,Q;
    vector<int> x,y,head,prev,node,key,dirty,did;
    vector<long long> penalty;
    long long bad=0;long long scans=0;
    Graph(const Foot& v,int c,int q,vector<int> xx,vector<int> yy):f(v),L(v.x.size()),C(c),Q(q),
      x(move(xx)),y(move(yy)),head(c*q,-1),prev(L,-1),node(L,-1),key(L,-1),penalty(c*q),did(c*q,-1){
        for(int i=0;i<L;++i)insert(i);
    }
    int val(int u)const { return u<L?x[u]:y[u-L]; }
    int radix(int u)const { return u<L?Q:C; }
    void set(int u,int a){if(u<L)x[u]=a;else y[u-L]=a;}
    bool clash(int a,int b) const {
        if(f.d[a]!=f.d[b])return true;
        if(a+1<L&&b+1<L&&x[a+1]>=0&&x[b+1]>=0&&x[a+1]!=x[b+1])return true;
        int na=f.next[a],nb=f.next[b];
        return na>=0&&nb>=0&&y[na]>=0&&y[nb]>=0&&y[na]!=y[nb];
    }
    void adjust(int k,int d){
        long long before=penalty[k];penalty[k]+=d;bad+=d;
        if(!before&&penalty[k]){did[k]=dirty.size();dirty.push_back(k);}
        if(before&&!penalty[k]){
            const int i=did[k],u=dirty.back();
            dirty[i]=u;did[u]=i;dirty.pop_back();did[k]=-1;
        }
        assert(penalty[k]>=0);
    }
    void insert(int i){
        if(x[i]<0||y[i]<0){key[i]=-1;return;}
        int g=x[i]*C+y[i];key[i]=g;
        int count=0;
        for(int j=head[g];j>=0;j=node[j]){count+=clash(i,j);++scans;}
        adjust(g,count);
        node[i]=head[g];prev[i]=-1;
        if(head[g]>=0)prev[head[g]]=i;
        head[g]=i;
    }
    void remove(int i){
        int g=key[i],count=0;if(g<0)return;
        for(int j=head[g];j>=0;j=node[j])if(i!=j){count+=clash(i,j);++scans;}
        adjust(g,-count);
        if(prev[i]>=0)node[prev[i]]=node[i];else head[g]=node[i];
        if(node[i]>=0)prev[node[i]]=prev[i];
        key[i]=-1;
    }
    // One occurrence affects its own transition and at most one producer.
    pair<int,int> impact(int u)const{
        if(u<L)return {u,u-1};
        const int i=u-L;return {i,f.previous[i]};
    }
    void assign(int u,int a,int v=-1,int b=0){
        assert(u>0&&u<2*L&&v!=u&&v!=0&&a>=-1&&a<radix(u));
        if(v>=0)assert(b>=-1&&b<radix(v));
        auto [i,j]=impact(u);
        int used[4]{i,j,-1,-1},n=2;
        if(v>=0){auto [k,l]=impact(v);used[n++]=k;used[n++]=l;}
        for(int k=0;k<n;++k)if(used[k]>=0){
            if(find(used,used+k,used[k])!=used+k)used[k]=-1;
            else remove(used[k]);
        }
        set(u,a);if(v>=0)set(v,b);
        for(int k=0;k<n;++k)if(used[k]>=0)insert(used[k]);
    }
    void together(span<const pair<int,int>> a){
        assert(a.size()<=16);
        int work[32],n=0;
        for(auto [u,v]:a){
            assert(u>0&&u<2*L&&v>=-1&&v<radix(u));
            auto [x,y]=impact(u);
            for(int i:{x,y})if(i>=0&&find(work,work+n,i)==work+n)work[n++]=i;
        }
        for(int i=0;i<n;++i)remove(work[i]);
        for(auto [u,v]:a)set(u,v);
        for(int i=0;i<n;++i)insert(work[i]);
    }
    pair<int,int> witness(Rand& r)const{
        assert(!dirty.empty());
        int a=head[dirty[r.pick(dirty.size())]];
        int xs=-1,ys=-1;
        for(int i=a;i>=0;i=node[i]){
            if(f.d[a]!=f.d[i])return {a,i};
            if(i+1<L&&x[i+1]>=0){
                if(xs>=0&&x[xs+1]!=x[i+1])return {xs,i};
                xs=i;
            }
            if(int j=f.next[i];j>=0&&y[j]>=0){
                if(ys>=0&&y[f.next[ys]]!=y[j])return {ys,i};
                ys=i;
            }
        }
        std::abort();
    }
    Program emit()const{
        assert(!bad&&x[0]==0);
        Program out{C,Q,vector<int>(f.n),{}};
        vector<int> idx(C*Q,-1);
        for(int i=0;i<L;++i){
            const int c=y[i],q=x[i],s=i+1<L?x[i+1]:-1,z=f.next[i]>=0?y[f.next[i]]:-1;
            if(f.previous[i]<0)out.initial[f.pos[i]]=c;
            const int k=key[i];assert(k>=0);
            if(idx[k]<0){idx[k]=out.rules.size();out.rules.push_back({c,q,z,s,f.d[i]});}
            else{
                Rule& r=out.rules[idx[k]];
                assert(r.d==f.d[i]&&(r.a<0||z<0||r.a==z)&&(r.s<0||s<0||r.s==s));
                if(r.a<0)r.a=z;
                if(r.s<0)r.s=s;
            }
        }
        for(auto& r:out.rules){r.a=max(0,r.a);r.s=max(0,r.s);}
        return out;
    }
};
struct Target {
    vector<int> x,y,touch;
};
Target shrink(const Foot& f,const Program& a,int C,int Q,Rand& rng,int kind){
    Target z{f.x,f.y,{}};
    auto move=[&](vector<int>& v,int old,int now,int offset,bool preserve){
        if(old<=now)return;
        vector<int> freq(old),order(old);
        iota(order.begin(),order.end(),0);
        for(int c:v)++freq[c];
        vector<uint32_t> salt(old);
        for(auto& x:salt)x=rng.u();
        stable_sort(order.begin(),order.end(),[&](int x,int y){
            if(preserve&&(x==0||y==0))return x==0&&y!=0;
            if(kind%3==0)return tuple(-freq[x],salt[x])<tuple(-freq[y],salt[y]);
            if(kind%3==1)return tuple(-(freq[x]/4),salt[x])<tuple(-(freq[y]/4),salt[y]);
            return make_pair(-freq[x]/2-int(salt[x]&3),salt[x])<make_pair(-freq[y]/2-int(salt[y]&3),salt[y]);
        });
        vector<int> m(old,-1);
        for(int k=0;k<now;++k)m[order[k]]=k;
        for(int j=0;j<int(v.size());++j){
            const int c=m[v[j]];
            if(c<0){v[j]=rng.pick(now);z.touch.push_back(offset+j);}
            else v[j]=c;
        }
    };
    move(z.x,a.Q,Q,0,true);move(z.y,a.C,C,f.x.size(),false);
    assert(z.x[0]==0);
    return z;
}
optional<Program> repair(const Foot& f,const Program& old,int C,int Q,int steps,uint64_t seed,
                         Clock::time_point until,int mode,Stats& st){
    ++st.starts;
    Rand r{seed|1};Target z=shrink(f,old,C,Q,r,int(seed%3));
    Graph g(f,C,Q,move(z.x),move(z.y));st.initial+=g.bad;st.lc+=C;st.lp+=Q;
    shuffle(z.touch.begin(),z.touch.end(),mt19937(uint32_t(seed)));
    for(int u:z.touch){
        if(!g.bad||Clock::now()>=until)break;
        const int from=g.val(u),na=g.radix(u);
        long long best=g.bad;int w=from;
        for(int k=0;k<min(na,12);++k){
            const int to=na<=12?k:r.pick(na);if(to==g.val(u))continue;
            g.assign(u,to);if(g.bad<best)best=g.bad,w=to;
        }
        if(w!=g.val(u))g.assign(u,w);
        ++st.greedy;
    }
    long long closest=g.bad;
    for(int i=0;i<steps&&g.bad;++i){
        if((i&63)==0&&Clock::now()>=until)break;
        ++st.steps;
        const auto [j,k]=g.witness(r);
        const int L=g.L,u0=i%2?j:k,u1=u0==j?k:j;
        if(mode==4&&r.pick(4)==0){
            array<pair<int,int>,12> move{},old{};
            const bool state=r.pick(2)==0;
            const int R=state?Q:C,target=r.pick(R);
            const int G=g.key[u0];
            auto sig=[&](int i){
                return tuple(f.d[i],i+1<L?g.x[i+1]:-1,f.next[i]>=0?g.y[f.next[i]]:-1);
            };
            int count=0;
            for(int i=g.head[G];i>=0&&count<int(move.size());i=g.node[i]){
                int v=state?i:i+L;
                if(v>0&&g.val(v)!=target&&sig(i)==sig(u0)){
                    old[count]={v,g.val(v)};
                    move[count++]={v,target};
                }
            }
            if(count>=2){
                ++st.group_tests;
                const auto prev=g.bad;
                g.together(span(move).first(count));
                const auto delta=g.bad-prev;
                if(delta<=0||(delta<11&&double(r.u())*0x1p-32<exp(-delta/1.3))){
                    ++st.group_ok;++st.accept;closest=min(closest,g.bad);
                }else g.together(span(old).first(count));
                continue;
            }
        }
        int vars[8],nn=0;
        auto offer=[&](int x){if(x>0&&find(vars,vars+nn,x)==vars+nn)vars[nn++]=x;};
        for(int a:{u0,u1}){
            offer(a);offer(a+L);
            if(a+1<L)offer(a+1);
            if(f.next[a]>=0)offer(f.next[a]+L);
        }
        assert(nn);
        int u=vars[r.pick(nn)],v=-1,pre=g.val(u),b=-1,other=0;
        bool grouped=false;
        int t=r.pick(g.radix(u));
        if((mode==2||mode==4)&&r.pick(5)==0){
            // Permit an exact two-occurrence exchange, or make two currently
            // conflicting outputs agree without changing their shared input.
            if(r.pick(2)==0&&u0+1<L&&u1+1<L){
                u=u0+1;v=u1+1;pre=g.val(u);b=g.val(v);
                const int to=r.pick(Q);t=other=to;
            }else if(f.next[u0]>=0&&f.next[u1]>=0&&f.next[u0]!=f.next[u1]){
                u=f.next[u0]+L;v=f.next[u1]+L;pre=g.val(u);b=g.val(v);
                const int to=r.pick(C);t=other=to;
            }else{
                for(int slot=0;slot<nn;++slot){
                    int a=vars[slot];
                    if(a!=u&&(a<L)==(u<L)&&g.val(a)!=pre){v=a;b=g.val(v);t=b;other=pre;break;}
                }
            }
            grouped=v>=0;
            st.pairs+=grouped;
        }
        if(t==pre&&(!grouped||b==other))continue;
        const long long before=g.bad;
        g.assign(u,t,v,other);
        const long long delta=g.bad-before;
        // Temperature changes exploration of the conflict potential, never
        // what's considered legal or acceptably better than the saved program.
        const double progress=(i%1024)/1024.;
        const double temp=(i<steps/2?1.8:1.2)*(1.-.75*progress);
        bool ok=delta<=0;
        if(!ok&&delta<12)ok=double(r.u())*0x1p-32<exp(-delta/temp);
        if(!ok)g.assign(u,pre,v,b);
        else {++st.accept;st.pair_accept+=grouped;st.varq+=(u<L);st.varc+=(u>=L);closest=min(closest,g.bad);}
    }
    st.nodes+=g.scans;st.best_penalty=min(st.best_penalty,closest);
    if(g.bad)return nullopt;
    ++st.win;return g.emit();
}
enum class Found {none,solved,bounded};
struct Search {
    Graph& g;
    const vector<int>& pending;
    Clock::time_point until;
    int nodes=0,cap=0;
    Found go(){
        if(++nodes>cap||Clock::now()>=until)return Found::bounded;
        int opt=-1;
        vector<int> best;
        for(int u:pending){
            if(g.val(u)>=0)continue;
            vector<int> legal;
            for(int v=0;v<g.radix(u);++v){
                g.assign(u,v);
                if(!g.bad)legal.push_back(v);
                g.assign(u,-1);
                if(best.size()&&legal.size()>=best.size())break;
            }
            if(Clock::now()>=until)return Found::bounded;
            if(legal.empty())return Found::none;
            if(opt<0||legal.size()<best.size())opt=u,best=move(legal);
            if(best.size()==1)break;
        }
        if(opt<0)return Found::solved;
        for(int a:best){
            g.assign(opt,a);
            const Found r=go();
            if(r==Found::solved)return r;
            g.assign(opt,-1);
            if(r==Found::bounded)return r;
        }
        return Found::none;
    }
};
optional<Program> exact_target(const Foot& f,const Program& old,int which,Clock::time_point stop,Stats& stats){
    const bool state=which%2==0;const int size=state?old.Q:old.C;
    if(size<2)return nullopt;
    vector<int> v(size);for(int c:state?f.x:f.y)++v[c];
    vector<int> order;for(int i=int(state);i<size;++i)order.push_back(i);
    stable_sort(order.begin(),order.end(),[&](int a,int b){return v[a]<v[b];});
    const int r=(which/2)%order.size(),remove=order[r];
    if(v[remove]>24){++stats.exact_skip;return nullopt;}
    const auto until=min(stop,Clock::now()+chrono::milliseconds(6));
    vector<int> y=f.y,x=f.x,pend;
    auto& s=state?x:y;
    for(int i=0;i<int(s.size());++i){
        if(s[i]==remove){s[i]=-1;pend.push_back((state?0:x.size())+i);}
        else s[i]-=s[i]>remove;
    }
    Graph g(f,old.C-!state,old.Q-state,move(x),move(y));
    assert(!g.bad); // Patched values are unknown; assigned entries are unchanged up to relabeling.
    ++stats.exact_calls;
    Search try_this{g,pend,until,0,360};
    const auto found=try_this.go();
    stats.exact_nodes+=try_this.nodes;stats.nodes+=g.scans;
    if(found==Found::bounded){++stats.exact_bounded;return nullopt;}
    if(found==Found::none){++stats.exact_dead;return nullopt;}
    ++stats.win;return g.emit();
}

void improve(const Problem& p,Program& best,Clock::time_point global,int maxms=CTX_MS,int forced=-1,Stats* dest=nullptr){
    const auto start=Clock::now(),limit=min(global,start+chrono::milliseconds(maxms));
    if(start>=limit)return;
    Stats d;
    const int mode=forced<0?CTX_MODE:forced;
    Foot f=extract(p,best);
    const int init=best.cost();
    int still=0;
    auto expected=exercised(p,best,false);
    for(int rep=0;Clock::now()<limit&&best.cost()>2;++rep){
        int c=best.C,q=best.Q;
        switch(rep%4){
            case 0:--q;break;
            case 1:--c;break;
            case 2:q-=2;++c;break;
            case 3:c-=2;++q;break;
        }
        if(c<1||q<1)continue;
        uint64_t seed=823482399ULL+13893249ULL*(rep+1)+uint64_t(best.cost())*3141923u;
        auto res=mode==3?exact_target(f,best,rep,limit,d):repair(f,best,c,q,4608,seed,limit,mode,d);
        if(res){
            auto check=exercised(p,*res,false);
            assert(check.length==expected.length&&check.digest==expected.digest&&res->cost()==best.cost()-1);
            best=move(*res);f=extract(p,best);still=0;
        }else ++still;
    }
    if(AHC056_TRACE)cerr<<"CTX "<<init<<' '<<best.cost()<<' '<<d.starts<<' '<<d.greedy<<' '<<d.steps
       <<' '<<d.accept<<' '<<d.pairs<<' '<<d.pair_accept<<' '<<d.win<<' '<<d.nodes
       <<' '<<d.varq<<' '<<d.varc<<' '<<(d.best_penalty==LLONG_MAX?-1:d.best_penalty)<<' '<<still<<' '
       <<d.exact_calls<<' '<<d.exact_nodes<<' '<<d.exact_dead<<' '<<d.exact_bounded<<' '<<d.exact_skip<<' '<<d.group_tests<<' '<<d.group_ok<<'\n';
    if(dest)*dest=d;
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
        const auto cap=min(begin+chrono::milliseconds(1560),Clock::now()+chrono::milliseconds(WILD_MS));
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
        const auto cap=min(begin+chrono::milliseconds(1560),Clock::now()+chrono::milliseconds(WILD_MS));
        const int old=best.cost(),mid=best.Q;
        vector<int> a,b;exercised(p,best,false,&a,&b);p.positions.swap(a);p.dirs.swap(b);
        WildCompile w(p.t);
        auto cand=[&](int q) {
            if(q<2||q>qmax||q+1>=best.cost()||Clock::now()>=cap)return;
            retain(w.compile(p,q,WILD_STYLE));
        };
        for(int j=0;j<16&&Clock::now()<cap;++j){cand(mid+j);if(j)cand(mid-j);}
        if constexpr(!WILD_FIXED)for(int r=0;Clock::now()<cap;++r){
            p.reroute(dist,873029+r,true);
            for(int off:{0,-1,1,-2,2,-3,3,-5,5})cand(mid+off);
        }
        if(AHC056_TRACE)cerr<<"WILD "<<old<<' '<<best.cost()<<' '<<w.attempts<<' '<<w.entries<<' '
            <<w.unobserved<<' '<<w.reused<<' '<<w.bound<<' '<<w.checks<<' '<<w.nodes<<' '<<w.rescue<<'\n';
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
static long long slow(const ctx56::Foot& f,const vector<int>& x,const vector<int>& y){
    int L=x.size();long long bad=0;
    for(int i=0;i<L;++i)if(x[i]>=0&&y[i]>=0)for(int j=0;j<i;++j)if(x[i]==x[j]&&y[i]==y[j]){
        if(f.d[i]!=f.d[j]){++bad;continue;}
        const int u=i+1<L?x[i+1]:-1,v=j+1<L?x[j+1]:-1;
        if(u>=0&&v>=0&&u!=v){++bad;continue;}
        const int a=f.next[i]>=0?y[f.next[i]]:-1,b=f.next[j]>=0?y[f.next[j]]:-1;
        if(a>=0&&b>=0&&a!=b)++bad;
    }
    return bad;
}
static void units(){
    ctx56::Rand r;
    int moved=0,batches=0,pruned=0,brute=0;
    for(int it=0;it<1200;++it){
        ctx56::Foot a;a.n=4+r.pick(7);
        vector<int> latest(a.n,-1);
        int n=6+r.pick(64),C=2+r.pick(6),Q=2+r.pick(8);
        for(int i=0;i<n;++i){
            int v=r.pick(a.n);
            a.pos.push_back(v);a.d.push_back(r.pick(5));a.x.push_back(i?r.pick(Q):0);a.y.push_back(r.pick(C));
            a.previous.push_back(latest[v]);a.next.push_back(-1);
            if(latest[v]>=0)a.next[latest[v]]=i;
            latest[v]=i;
        }
        ctx56::Graph g(a,C,Q,a.x,a.y);
        assert(g.bad==slow(a,g.x,g.y));
        for(int k=0;k<128;++k){
            int u=1+r.pick(2*n-1),v=(k&1)?-1:1+r.pick(2*n-1);
            if(u==v)v=-1;
            int p=g.val(u),q=v>=0?g.val(v):-1;
            g.assign(u,r.pick(g.radix(u)+1)-1,v,v>=0?r.pick(g.radix(v)+1)-1:0);
            assert(g.bad==slow(a,g.x,g.y));
            if(g.bad) {
                auto [i,j]=g.witness(r);assert(g.clash(i,j)&&g.key[i]==g.key[j]);
            }
            ++moved;
            if(k%3==0){g.assign(u,p,v,q);++moved;assert(g.bad==slow(a,g.x,g.y));}
        }
    }
    for(int it=0;it<600;++it){
        ctx56::Foot a;a.n=8;
        int n=22+r.pick(40),C=4,Q=4;
        vector<int> last(a.n,-1);
        for(int i=0;i<n;++i){
            int v=r.pick(a.n);
            a.pos.push_back(v);a.d.push_back(r.pick(5));a.x.push_back(i?r.pick(Q):0);a.y.push_back(r.pick(C));
            a.previous.push_back(last[v]);a.next.push_back(-1);
            if(last[v]>=0)a.next[last[v]]=i;last[v]=i;
        }
        ctx56::Graph g(a,C,Q,a.x,a.y);
        for(int z=0;z<50;++z){
            vector<pair<int,int>> ch,undo;
            unsigned want=2+r.pick(11);
            while(ch.size()<want){
                int u=1+r.pick(2*n-1);
                if(find_if(ch.begin(),ch.end(),[&](auto p){return p.first==u;})!=ch.end())continue;
                undo.emplace_back(u,g.val(u));
                ch.emplace_back(u,r.pick(g.radix(u)+1)-1);
            }
            g.together(ch);++batches;assert(g.bad==slow(a,g.x,g.y));
            if(z%3){g.together(undo);++batches;assert(g.bad==slow(a,g.x,g.y));}
        }
    }
    for(int it=0;it<800;++it){
        ctx56::Foot a;a.n=3;vector<int> latest(a.n,-1);
        int n=8+r.pick(5),C=2+r.pick(2),Q=2+r.pick(2);
        for(int i=0;i<n;++i){
            int v=r.pick(a.n);
            a.pos.push_back(v);a.d.push_back(r.pick(4));a.x.push_back(i?r.pick(Q):0);a.y.push_back(r.pick(C));
            a.previous.push_back(latest[v]);a.next.push_back(-1);
            if(latest[v]>=0)a.next[latest[v]]=i;
            latest[v]=i;
        }
        ctx56::Graph g(a,C,Q,a.x,a.y);
        vector<int> u;
        while(u.size()<4){
            int k=1+r.pick(2*n-1);
            if(find(u.begin(),u.end(),k)==u.end())u.push_back(k),g.assign(k,-1);
        }
        auto x=g.x,y=g.y;
        bool yes=false;
        auto ref=[&](auto&& self,int i)->void{
            if(i==int(u.size())){yes|=slow(a,x,y)==0;++brute;return;}
            const int k=u[i];
            auto& a=k<n?x[k]:y[k-n];
            for(int v=0;v<(k<n?Q:C);++v){a=v;self(self,i+1);}
            a=-1;
        };
        ref(ref,0);
        ctx56::Search exact{g,u,Clock::now()+chrono::seconds(1),0,10000};
        const auto got=exact.go();
        assert(got!=ctx56::Found::bounded&& (got==ctx56::Found::solved)==yes);
        if(got==ctx56::Found::solved){assert(!slow(a,g.x,g.y));g.emit();}
        ++pruned;
    }
    cout<<moved<<" reversible occurrence assignments and "<<batches<<" batch updates, "<<pruned<<" partial exact CSPs, "<<brute<<" exhaustive assignments\n";
}
int main(int argc,char**argv){
    if(argc==1){units();return 0;}
    assert(argc==3);
    const string arm=argv[1];
    ios::sync_with_stdio(false);cin.tie(nullptr);
    Problem p;p.read();
    Program a;
    ifstream in(argv[2]);int M;in>>a.C>>a.Q>>M;
    a.initial.resize(p.n*p.n);for(int& z:a.initial)in>>z;
    for(int i=0;i<M;++i){
        int c,q,x,s;char d;in>>c>>q>>x>>s>>d;
        int v=string("UDLRS").find(d);
        assert(in&&v>=0&&v<=4);
        a.rules.push_back({c,q,x,s,v});
    }
    auto base=exercised(p,a,false);
    const auto f=ctx56::extract(p,a);
    p.positions=f.pos;p.dirs=f.d;
    auto best=a;
    ctx56::Stats stat;
    const auto t0=Clock::now(),limit=t0+chrono::seconds(20);
    if(arm=="old"){
        WildCompile w(p.t);
        for(int off:{0,-1,1,-2,2,-3,3,-4,4}){
            int q=a.Q+off;
            if(q>=2&&q<=int(f.pos.size())){
                auto b=w.compile(p,q,WILD_STYLE);
                if(b.cost()<best.cost())best=move(b);
            }
        }
        cerr<<"WORK "<<w.attempts<<' '<<w.nodes<<' '<<w.reused<<"\n";
    }else for(int z=0;z<12;++z){
        int c=a.C,q=a.Q;
        switch(z%4){case 0:--q;break;case 1:--c;break;case 2:q-=2;++c;break;case 3:c-=2;++q;break;}
        if(c<1||q<1)continue;
        uint64_t seed=823482399ULL+13893249ULL*(z+1)+uint64_t(a.cost())*3141923u;
        auto r=arm=="exact"?ctx56::exact_target(f,a,z,limit,stat):ctx56::repair(f,a,c,q,4608,seed,limit,arm=="single"?1:arm=="group"?4:2,stat);
        if(r&&r->cost()<best.cost())best=move(*r);
    }
    double sec=chrono::duration<double>(Clock::now()-t0).count();
    auto x=exercised(p,best,false);
    assert(base.digest==x.digest&&base.length==x.length);
    cerr<<"FIX "<<a.cost()<<' '<<best.cost()<<' '<<stat.starts<<' '<<stat.steps<<' '<<stat.pairs<<' '<<stat.win
        <<' '<<stat.exact_calls<<' '<<stat.exact_nodes<<' '<<stat.exact_dead<<' '<<stat.exact_bounded<<' '<<stat.nodes<<' '<<sec<<'\n';
    p.print(best);
}
