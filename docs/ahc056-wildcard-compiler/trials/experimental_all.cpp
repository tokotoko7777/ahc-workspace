#ifndef WILD_HYBRID
#define WILD_HYBRID 0
#endif
#ifndef WILD_FUZZ
#define WILD_FUZZ 0
#endif
#ifndef WILD_FAST
#define WILD_FAST 1
#endif
#ifndef WILD_STYLE
#define WILD_STYLE 2
#endif
#ifndef WILD_MS
#define WILD_MS 165
#endif
#ifndef WILD_FIXED
#define WILD_FIXED 0
#endif
#ifndef PATCH_MODE
#define PATCH_MODE 2
#endif
#ifndef PATCH_MS
#define PATCH_MS 155
#endif
#ifndef CTX_MODE
#define CTX_MODE 0
#endif
#ifndef STATE_MODE
#define STATE_MODE 2
#endif
#ifndef STATE_MS
#define STATE_MS 140
#endif
#ifndef JOINT_MODE
#define JOINT_MODE 2
#endif
#ifndef JOINT_MS
#define JOINT_MS 130
#endif
#ifndef JOINT_RATIO
#define JOINT_RATIO 60
#endif
#ifndef LATE_MODE
#define LATE_MODE 2
#endif
#ifndef LATE_MS
#define LATE_MS 130
#endif
#ifndef LATE_VARIANT
#define LATE_VARIANT 0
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
// Assign free input colors before interning, preserving all later obligations.
struct PaletteCompile {
    FlatCompile mem;
    int64_t compile_count=0, entries=0, directed=0, bridges=0, holes=0;
    explicit PaletteCompile(size_t n):mem(n){}
    Program compile(const Problem& p,int Q,int style) {
        ++compile_count;
        const int len=p.positions.size(),count=p.n*p.n;
        vector<int> prev(len,-1),last(count,-1);
        for(int i=0;i<len;++i){int v=p.positions[i];prev[i]=last[v];last[v]=i;}
        const int stride=(len+64)/64;
        vector<uint64_t> used(Q*stride);
        vector<int> load(Q),lowest(Q),h((len+1)*4,-1),back(Q*4,-1),chain,reserve;
        chain.reserve(len);reserve.reserve(len);
        vector<array<int,4>> supports(len+1);
        array<array<int,8>,4> popular;
        for(auto& a:popular)a.fill(-1);
        Program ans{1,Q,vector<int>(count),{}};
        ans.rules.reserve(len);
        ++mem.epoch;
        if(!mem.epoch){ranges::fill(mem.stamp,0);++mem.epoch;}
        auto key=[&](int a,int s,int d){return (uint64_t(a)*Q+s)*4+d;};
        auto occupied=[&](int c,int q){return (used[q*stride+(c>>6)]>>(c&63))&1;};
        auto flag=[&](int c,int q){
            used[q*stride+(c>>6)]|=uint64_t(1)<<(c&63);
            if(c==lowest[q]){
                const int start=c>>6;
                for(int w=start;w<stride;++w){
                    uint64_t free=~used[q*stride+w];
                    if(free){lowest[q]=64*w+int(countr_zero(free));break;}
                }
            }
        };
        auto note=[&](int a,int d){
            ++supports[a][d];
            auto& top=popular[d];
            int pos=7;
            for(int j=0;j<8;++j)if(top[j]==a){pos=j;break;}
            if(top[pos]!=a&&(top[pos]>=0&&pair{supports[top[pos]][d],-top[pos]}>pair{supports[a][d],-a}))return;
            top[pos]=a;
            while(pos&&(top[pos-1]<0||pair{supports[top[pos-1]][d],-top[pos-1]}<pair{supports[a][d],-a})){
                swap(top[pos-1],top[pos]);--pos;
            }
        };
        int next=0,maxc=0;
        for(int i=len-1;i>=0;--i){
            const int v=p.positions[i],a=ans.initial[v],d=p.dirs[i];
            const auto k=key(a,next,d);
            const int idx=mem.find(k);
            if(mem.stamp[idx]==mem.epoch){
                ans.initial[v]=mem.symbol[idx];next=mem.state[idx];continue;
            }
            ++entries;
            const int j=prev[i],prev_d=j<0?-1:p.dirs[j];
            int minload=int(min_element(load.begin(),load.end())-load.begin());
            const int low=load[minload],slack=style==4?3:2;
            array<int,9> cand{};int count=0;
            auto add=[&](int q) {
                if(count==int(cand.size())||load[q]>low+slack)return;
                for(int z=0;z<count;++z)if(cand[z]==q)return;
                cand[count++]=q;
            };
            add(minload);add(next);
            if(i>0&&p.positions[i-1]!=v){
                int t=ans.initial[p.positions[i-1]]*4+p.dirs[i-1];
                for(int e=h[t],checked=0;e>=0&&checked<20&&count<7;e=chain[e],++checked)add(ans.rules[e].s);
            }
            for(int q=0;q<Q&&count<4;++q)if(load[q]==low)add(q);
            if(style==4){
                for(int q=Q-1;q>=0&&count<7;--q)if(load[q]<=low+1)add(q);
            }
            int best=INT_MIN,bq=minload,bc=lowest[bq],bg=0,bd=0;
            for(int m=0;m<count;++m) {
                const int q=cand[m];
                // Virtual reverse replay. Only already interned rows are used.
                int qend=q, reached=-1,early=0;
                int cells[9],values[9],siz=0;
                const int depth=style==1?2:style==4?8:5;
                for(int z=i-1;z>=0&&i-z<=depth;--z){
                    int cell=p.positions[z];
                    if(cell==v){if(z==j)reached=qend;break;}
                    int ink=ans.initial[cell],e=0;
                    for(;e<siz;++e)if(cells[e]==cell){ink=values[e];break;}
                    const int id=mem.find(key(ink,qend,p.dirs[z]));
                    if(mem.stamp[id]!=mem.epoch)break;
                    early+=i-z<=3;
                    cells[e]=cell;values[e]=mem.symbol[id];if(e==siz)++siz;
                    qend=mem.state[id];
                }
                array<int,7> inks{};int ni=0;
                auto put=[&](int c,bool force=false){
                   if(c<0||(!force&&(c>maxc||occupied(c,q)))||ni==int(inks.size()))return;
                   for(int w=0;w<ni;++w)if(inks[w]==c)return;
                   inks[ni++]=c;
                };
                put(lowest[q],true);
                if(reached>=0&&prev_d>=0&&style!=1) {
                    for(int z=back[reached*4+prev_d],seen=0;z>=0&&seen<20&&ni<4;z=reserve[z],++seen)
                        put(ans.rules[z].a);
                }
                if(prev_d>=0&&style!=3)for(int c:popular[prev_d]){if(ni>=6)break;put(c);}
                for(int z=0;z<ni;++z){
                    const int c=inks[z];
                    int exact=0,dir=prev_d<0?0:min(4,supports[c][prev_d]);
                    if(reached>=0&&prev_d>=0){int x=mem.find(key(c,reached,prev_d));exact=mem.stamp[x]==mem.epoch;}
                    int value=8*min(early,2)+10*exact+(style==3?0:dir*(style==1?3:2))
                       -3*(load[q]-low)-(c>maxc)*8+(q==next)-(c!=lowest[q]);
                    if(value>best||(value==best&&pair{c,q}<pair{bc,bq})){best=value;bq=q;bc=c;bg=exact;bd=dir;}
                }
            }
            holes+=bc!=lowest[bq];directed+=bd>0;bridges+=bg;
            ++load[bq];flag(bc,bq);maxc=max(maxc,bc);
            mem.stamp[idx]=mem.epoch;mem.key[idx]=k;mem.symbol[idx]=bc;mem.state[idx]=bq;
            const int g=a*4+d,f=next*4+d;
            chain.push_back(h[g]);h[g]=int(ans.rules.size());
            reserve.push_back(back[f]);back[f]=int(ans.rules.size());
            note(a,d);
            ans.rules.push_back({bc,bq,a,next,d});ans.initial[v]=bc;next=bq;
        }
        ans.C=maxc+1;
        auto relabel=[&](int q){return q==next?0:q==0?next:q;};
        for(auto& r:ans.rules){r.q=relabel(r.q);r.s=relabel(r.s);}
        return ans;
    }
};

// Compile backwards while choosing the route. For each predecessor, its
// destination color and next state are already known in the suffix.
struct JointCompiler {
    FlatCompile im;
    int64_t tests=0,rows=0,reused=0,detours=0,forcedShortest=0;
    explicit JointCompiler(int t):im(t){}
    Program compile(const Problem& p,const vector<vector<int>>& distance,int Q,int seed,
                    int extra,int style,Clock::time_point stop){
        ++tests;
        Program out{1,Q,vector<int>(p.n*p.n),{}};
        vector<int> load(Q);
        vector<int> h((p.t+1)*4,-1),chain;
        chain.reserve(p.t);
        out.rules.reserve(p.t);
        ++im.epoch;
        if(!im.epoch){ranges::fill(im.stamp,0);++im.epoch;}
        auto key=[&](int a,int s,int d){return (uint64_t(a)*Q+s)*4+d;};
        auto direction=[&](int a,int b){
            const int z=b-a;
            return z==-p.n?0:z==p.n?1:z==-1?2:3;
        };
        uint64_t rnd=0x6941fec473d6013fULL^uint64_t(seed+199500)*0x9e3779b97f4a7c15ULL;
        auto jitter=[&](int u) {
            rnd^=rnd<<13;rnd^=rnd>>7;rnd^=rnd<<17;
            return int(rnd%u);
        };
        int v=p.stops.back(),next=0,remaining=extra,tried=0;
        int original=0;
        for(int i=1;i<p.k;++i)original+=distance[i-1][p.stops[i]];
        for(int b=p.k-2;b>=0;--b) {
            const int target=p.stops[b];
            const auto& dist=distance[b];
            int segment_extra=min(remaining,2*(1+dist[v]/4));
            int at_segment=v;
            while(v!=target){
                if((++tried&63)==0&&Clock::now()>=stop)return {};
                int best=INT_MIN,from=-1,bq=-1,slot=-1,bdir=-1,bt=0;
                const int minq=int(min_element(load.begin(),load.end())-load.begin()),minval=load[minq];
                for(int u:p.adj[v]){
                    int extra_step=1+dist[u]-dist[v];
                    assert(extra_step==0||extra_step==2);
                    if(extra_step>segment_extra)continue;
                    const int d=direction(u,v),a=out.initial[u],idx=im.find(key(a,next,d));
                    const bool hit=im.stamp[idx]==im.epoch;
                    if(!hit&&extra_step)continue;
                    const int older_limit=segment_extra-extra_step;
                    int q=hit?im.state[idx]:minq;
                    int look=0,wide=0;
                    if(u!=target){
                        for(int z:p.adj[u]){
                            if(dist[z]+1-dist[u]>older_limit)continue;
                            const int dd=direction(z,u),col=out.initial[z];
                            if(hit){
                                const int at=im.find(key(col,q,dd));
                                if(im.stamp[at]==im.epoch)++look;
                            }else{
                                for(int j=h[col*4+dd],cnt=0;j>=0&&cnt++<12;j=chain[j]){
                                    int qq=out.rules[j].s;
                                    int load_extra=load[qq]-minval;
                                    if(load_extra>(style==3?3:1))continue;
                                    int val=9-4*load_extra+(qq==next);
                                    if(val>look)look=val,q=qq;
                                }
                            }
                            wide+=h[col*4+dd]>=0;
                        }
                    }
                    int merit=jitter(style==0?12:style==1?27:style==2?7:16);
                    merit+=hit?(style==0?32:style==1?29:42):0;
                    merit+=hit?5*min(look,2):look;
                    merit+=wide*(style==3?3:1);
                    merit-=(load[q]-minval)*(hit?0:3);
                    if(extra_step)merit-=style==2?12:18;
                    if(u==target)merit+=1;
                    if(merit>best){best=merit;from=u;bq=q;slot=idx;bdir=d;bt=extra_step;}
                }
                assert(from>=0);
                if(bt){remaining-=bt;segment_extra-=bt;}
                const int a=out.initial[from],d=bdir;
                if(im.stamp[slot]==im.epoch){
                    ++reused;out.initial[from]=im.symbol[slot];next=im.state[slot];
                }else{
                    const int c=load[bq]++;
                    im.stamp[slot]=im.epoch;im.key[slot]=key(a,next,d);im.symbol[slot]=c;im.state[slot]=bq;
                    const int g=a*4+d;chain.push_back(h[g]);h[g]=out.rules.size();
                    out.rules.push_back({c,bq,a,next,d});out.initial[from]=c;next=bq;
                }
                v=from;
            }
            if(v==at_segment)++forcedShortest;
        }
        rows+=out.rules.size();detours+=extra-remaining;
        assert(tried==original+extra-remaining&&tried<=p.t);
        out.C=max(1,*max_element(load.begin(),load.end()));
        auto renumber=[&](int q){return q==next?0:q==0?next:q;};
        for(auto& r:out.rules){r.q=renumber(r.q);r.s=renumber(r.s);}
        return out;
    }
};

// The state-at-time sequence is free. Realize colors afresh after changing
// whole rule-use classes; this is not a quotient of an existing rule table.
struct StateSearch {
    struct Fit {
        Program prog;
        vector<int> use,load;
        int usedStates=0;
        int quality() const {
            const int lim=prog.C;
            int hot=0;
            for(int x:load)hot+=int(x==lim)*3+int(x+1==lim);
            return prog.cost()*2048+int(prog.rules.size())/2+hot*4;
        }
    };
    FlatCompile mem;
    vector<int> ident;
    int trials=0,active=0,reloc=0,narrow=0,windows=0;
    explicit StateSearch(size_t n):mem(n),ident(mem.stamp.size()){}
    static vector<int> steps(const Problem& p,const Program& prog,vector<int>& pos,vector<int>& dir) {
        vector<int> table(prog.C*prog.Q,-1),time_states;
        for(int i=0;i<int(prog.rules.size());++i){
            auto r=prog.rules[i];table[r.c*prog.Q+r.q]=i;
        }
        vector<int> color=prog.initial;
        int v=p.stops[0],q=0,at=1;
        while(at<p.k&&int(pos.size())<p.t){
            int k=table[color[v]*prog.Q+q];assert(k>=0);
            const auto r=prog.rules[k];
            pos.push_back(v);dir.push_back(r.d);time_states.push_back(q);
            color[v]=r.a;q=r.s;
            if(r.d<4){
                const int forward[]={-p.n,p.n,-1,1};
                const int to=v+forward[r.d];
                if(find(p.adj[v].begin(),p.adj[v].end(),to)!=p.adj[v].end())v=to;
            }
            if(v==p.stops[at])++at;
        }
        assert(at==p.k);
        time_states.push_back(q);
        return time_states;
    }
    Fit compile(const Problem& p,const vector<int>& trace,const vector<int>& dirs,
                const vector<int>& state,int Q) {
        Fit w;
        auto& out=w.prog;
        out.Q=Q;out.initial.assign(p.n*p.n,0);
        w.load.assign(Q,0);
        const int len=trace.size();
        w.use.resize(len);
        out.rules.reserve(len);
        ++mem.epoch;
        if(!mem.epoch){ranges::fill(mem.stamp,0);++mem.epoch;}
        for(int i=len-1;i>=0;--i){
            const int v=trace[i],d=dirs[i],a=out.initial[v],s=state[i+1],q=state[i];
            const uint64_t k=((uint64_t(a)*Q+s)*5+d)*Q+q;
            const int h=mem.find(k);
            if(mem.stamp[h]!=mem.epoch){
                mem.stamp[h]=mem.epoch;mem.key[h]=k;
                mem.symbol[h]=w.load[q]++;
                ident[h]=out.rules.size();
                out.rules.push_back({mem.symbol[h],q,a,s,d});
            }
            out.initial[v]=mem.symbol[h];w.use[i]=ident[h];
        }
        out.C=max(1,*max_element(w.load.begin(),w.load.end()));
        w.usedStates=count_if(w.load.begin(),w.load.end(),[](int v){return v>0;});
        return w;
    }
    static void emit(Fit& f,const vector<int>& time_states){
        const int start=time_states[0],tail=time_states.back(),Q=f.prog.Q;
        vector<int> map(Q,-1);
        map[start]=0;int q=1;
        for(int i=0;i<Q;++i)if(i!=start&&(f.load[i]||i==tail))map[i]=q++;
        for(auto& r:f.prog.rules){assert(map[r.q]>=0&&map[r.s]>=0);r.q=map[r.q];r.s=map[r.s];}
        f.prog.Q=q;
    }
    Program improve(const Problem& p,const Program& base,Clock::time_point stop,int style,
                    int seed=0){
        vector<int> trace,dirs;
        auto now=steps(p,base,trace,dirs);
        int Q=base.Q,len=trace.size();
        const auto began=Clock::now();
        const double allotted=max(1.0,chrono::duration<double>(stop-began).count()*1000);
        auto fixed=compile(p,trace,dirs,now,Q);
        assert(fixed.prog.cost()<=base.cost());
        Program best=base;
        auto keep=[&](){
            const int tail=now.back();
            if(fixed.prog.C+fixed.usedStates+(fixed.load[tail]==0)<best.cost()){
                auto copy=fixed;emit(copy,now);assert(copy.prog.cost()<best.cost());best=move(copy.prog);
            }
        };
        keep();
        vector<int> which[len>0?1:1];
        (void)which;
        vector<int> next(len+1),first,last;
        uint64_t rng=0x6287503d341c5199ULL+seed*139151;
        auto random=[&](int k){rng^=rng<<13;rng^=rng>>7;rng^=rng<<17;return int(rng%k);};
        int accepted=0,prev_accept=-1;
        vector<int> cand=now;
        auto incidence=[&](){
            first.assign(fixed.prog.rules.size(),-1);last.resize(len);
            for(int i=0;i<len;++i){int id=fixed.use[i];last[i]=first[id];first[id]=i;}
        };
        incidence();
        for(int it=0;Clock::now()<stop;++it){
            if(Q<=1||fixed.prog.rules.size()<=2)break;
            cand=now;
            int nQ=Q;
            const int worst=fixed.prog.C;
            int operation=random(20);
            if(style==1&&operation>=12)operation=0;
            if(style==2&&operation<4)operation=16;
            if(style==3&&operation<11)operation=13;
            if(operation<12){
                // Carry every occurrence of one or more input-rule classes,
                // so proven reuse within these classes need not be lost.
                int id=-1,source=-1;
                for(int j=0;j<7;++j){
                    int q=random(fixed.prog.rules.size()),s=fixed.prog.rules[q].q;
                    if(source<0||fixed.load[s]>fixed.load[source])id=q,source=s;
                }
                int sink=-1;
                for(int j=0;j<5;++j){
                    int q=random(Q);
                    if(q!=source&&(sink<0||fixed.load[q]<fixed.load[sink]))sink=q;
                }
                if(sink<0)continue;
                for(int i=first[id];i>=0;i=last[i])cand[i]=sink;
                if(operation>=10){
                    // Sometimes carry a related class in the same state column.
                    const auto x=fixed.prog.rules[id];
                    int z=-1;
                    for(int j=0;j<20;++j){
                        int rid=random(fixed.prog.rules.size());
                        auto y=fixed.prog.rules[rid];
                        if(rid!=id&&y.q==source&&(y.a==x.a||y.s==x.s||y.d==x.d)){z=rid;break;}
                    }
                    if(z>=0)for(int i=first[z];i>=0;i=last[i])cand[i]=sink;
                }
                ++reloc;
            }else if(operation<17){
                // Recolor both affected partitions after a state disappears.
                if(Q<=2)continue;
                int from=random(Q),into=random(Q-1);into+=into>=from;
                if(random(4)!=0){
                    for(int j=0;j<4;++j){
                        int q=random(Q);
                        if(q!=into&&fixed.load[q]<fixed.load[from])from=q;
                    }
                }
                for(int& z:cand){if(z==from)z=into;z-=z>from;}
                nQ=Q-1;++narrow;
            }else{
                int a=random(Q),b=random(Q-1);b+=b>=a;
                const int r=random(len),span=4+random(16+len/4),e=min(len+1,r+span);
                for(int j=r;j<e;++j)if(cand[j]==a||cand[j]==b)cand[j]=a+b-cand[j];
                ++windows;
            }
            auto trial=compile(p,trace,dirs,cand,nQ);
            ++trials;
            const int change=trial.quality()-fixed.quality();
            bool take=change<0;
            if(change==0)take=random(3)==0;
            if(change>0&&trial.prog.cost()<=best.cost()+1&&style!=1&&nQ==Q){
                const double spent=chrono::duration<double>(Clock::now()-began).count()*1000/allotted;
                int temperature=int((1.0-min(1.0,spent))*(style==3?570:980))+21;
                const int cutoff=int(100000*exp(-double(change)/temperature));
                take=random(100000)<cutoff;
            }
            if(take){
                Q=nQ;now.swap(cand);fixed=move(trial);incidence();keep();++active;++accepted;
                prev_accept=it;
            }
            // Escape repeated small changes by returning to the best trace.
            if(style==3&&it-prev_accept>850&&it%256==0){
                trace.clear();dirs.clear();now=steps(p,best,trace,dirs);
                Q=best.Q;fixed=compile(p,trace,dirs,now,Q);incidence();prev_accept=it;
            }
        }
        return best;
    }
};

struct RoutePatch {
    int trials=0,changed=0,accepted=0,lower=0,touches=0;
    Program solve(Problem& p,const Program& base,FlatCompile& flat,
                  const vector<vector<int>>& right,int qmax,Clock::time_point stop,
                  int style) {
        vector<int> pos,act;
        (void)StateSearch::steps(p,base,pos,act);
        p.positions=move(pos);p.dirs=move(act);
        vector<int> start(1,0);
        for(int i=0;i+1<p.k;++i)start.push_back(start.back()+right[i][p.stops[i]]);
        if(start.back()!=int(p.positions.size()))return base;
        vector<array<int,4>> uses(p.n*p.n);
        for(int i=0;i<int(p.positions.size());++i)++uses[p.positions[i]][p.dirs[i]];
        vector<int> usable,bits;
        for(int i=0;i+1<p.k;++i){
            bool flex=false;
            for(int j=start[i];j<start[i+1];++j){
                const int v=p.positions[j];
                int c=0;for(int z:p.adj[v])c+=right[i][z]+1==right[i][v];
                flex|=c>1;
            }
            if(flex)usable.push_back(i);
        }
        if(usable.empty())return base;
        auto best=base,current=base;
        auto bestpos=p.positions,bestact=p.dirs;
        uint64_t rnd=0x4563e5ffb193fe6dULL;
        auto random=[&](int m){
            rnd^=rnd<<13;rnd^=rnd>>7;rnd^=rnd<<17;return int(rnd%m);
        };
        auto step=[&](int f,int t){
            int x=t-f;return x==-p.n?0:x==p.n?1:x==-1?2:3;
        };
        const auto begins=Clock::now();
        const auto sec=max(0.0001,chrono::duration<double>(stop-begins).count());
        vector<int> oldPos,oldDir;
        vector<int> selected;
        int unchanged=0,stable=0;
        auto restore_best=[&](){
            p.positions=bestpos;p.dirs=bestact;current=best;
            ranges::fill(uses,array<int,4>{});
            for(int i=0;i<int(p.positions.size());++i)++uses[p.positions[i]][p.dirs[i]];
        };
        for(int j=0;Clock::now()<stop;++j){
            int b=1;
            if(j%6==0)b=1+random(7);
            else if(j%3==0)b=2;
            b=min(b,int(usable.size()));
            selected.clear();oldPos.clear();oldDir.clear();
            for(int f=0;f<b;){
                int k=usable[random(usable.size())];
                if(find(selected.begin(),selected.end(),k)==selected.end())selected.push_back(k),++f;
            }
            sort(selected.begin(),selected.end());
            for(int s:selected)for(int j=start[s];j<start[s+1];++j){
                --uses[p.positions[j]][p.dirs[j]];
                oldPos.push_back(p.positions[j]);oldDir.push_back(p.dirs[j]);
            }
            bool diff=false;int original=0;
            for(int s:selected){
                int from=p.stops[s],last=start[s]?p.dirs[start[s]-1]:-1;
                const int band=random(4);
                for(int j=start[s];j<start[s+1];++j){
                    int merit=INT_MIN,next=-1,d=-1;
                    for(int to:p.adj[from])if(right[s][to]+1==right[s][from]){
                        const int dir=step(from,to);
                        int a=uses[from][dir],meet=0;
                        if(j+1<start[s+1]){
                            for(int w:p.adj[to])
                                if(right[s][w]+1==right[s][to])meet=max(meet,uses[to][step(to,w)]);
                        }else if(j+1<int(p.dirs.size()))meet=(p.dirs[j+1]==dir?3:0);
                        int val=random(30+band*21)+(style?6:4)*min(a,4)
                               +3*min(meet,3)+(dir==last)*(band%2?18:7);
                        if(val>merit){merit=val;next=to;d=dir;}
                    }
                    assert(next>=0);
                    p.positions[j]=from;p.dirs[j]=d;++uses[from][d];
                    diff|=from!=oldPos[original]||d!=oldDir[original];
                    ++original;from=next;last=d;
                }
                assert(from==p.stops[s+1]);
            }
            ++trials;touches+=b;
            if(!diff)continue;
            ++changed;
            Program trial;
            trial.C=INT_MAX/4;
            array<int,4> qset={current.Q,best.Q,current.Q+random(5)-2,current.Q+random(9)-4};
            int zCount=style==2?4:3;
            for(int a=0;a<zCount&&Clock::now()<stop;++a){
                int q=qset[a];
                if(q<2||q>qmax||q+1>=trial.cost()||find(qset.begin(),qset.begin()+a,q)!=qset.begin()+a)continue;
                for(int mode:{4,5}){
                    auto t=flat.compile(p,q,mode);
                    if(pair{t.cost(),t.rules.size()}<pair{trial.cost(),trial.rules.size()})trial=move(t);
                }
            }
            if(trial.cost()<best.cost()){
                best=trial;bestpos=p.positions;bestact=p.dirs;
                ++lower;stable=0;
            }else ++stable;
            bool take=trial.cost()<current.cost();
            if(trial.cost()==current.cost()&&(trial.rules.size()<=current.rules.size()+max(1,int(current.rules.size())/100)
                 ||random(3)==0))take=true;
            if(style>=2&&trial.cost()==current.cost()+1&&trial.cost()<=best.cost()+1){
                double f=chrono::duration<double>(Clock::now()-begins).count()/sec;
                take=random(1000)<int(190*max(0.0,1-f));
            }
            if(take){current=move(trial);++accepted;unchanged=0;}
            else {
                int r=0;
                for(int s:selected)for(int j=start[s];j<start[s+1];++j){
                    --uses[p.positions[j]][p.dirs[j]];
                    p.positions[j]=oldPos[r];p.dirs[j]=oldDir[r];++r;
                    ++uses[p.positions[j]][p.dirs[j]];
                }
                ++unchanged;
            }
            if((unchanged>200||stable>900)&&style==2){restore_best();stable=unchanged=0;}
        }
        return best;
    }
};

static Program context_search(const Problem& p,const Program& best,Clock::time_point stop,int kind){
    vector<int> pos,d;
    StateSearch::steps(p,best,pos,d);
    int n=pos.size();
    vector<int> pv(n,-1),nx(n,-1),at(p.n*p.n,-1),left(n),right(n);
    for(int i=0;i<n;++i){pv[i]=at[pos[i]];at[pos[i]]=i;}
    ranges::fill(at,-1);
    for(int i=n-1;i>=0;--i){nx[i]=at[pos[i]];at[pos[i]]=i;}
    for(int i=0;i<n;++i)left[i]=(i>0&&d[i-1]==d[i]?left[i-1]+1:0);
    for(int i=n-1;i>=0;--i)right[i]=(i+1<n&&d[i+1]==d[i]?right[i+1]+1:0);
    StateSearch s(p.t);
    vector<int> state(n+1);
    Program out=best;
    for(int j=0;Clock::now()<stop;++j){
        const int form=j%18,sub=1+j/18;
        if(sub>12)break;
        int Q=sub*4;
        if(Q+1>=out.cost())continue;
        for(int i=0;i<n;++i){
            const int last=i?d[i-1]:4,next=i+1<n?d[i+1]:4,
              later=nx[i]>=0?d[nx[i]]:4,early=pv[i]>=0?d[pv[i]]:4;
            int g=d[i],q=0;
            switch(form){
                case 0:q=left[i];break;
                case 1:q=right[i];break;
                case 2:q=left[i]+right[i]*3;break;
                case 3:q=last;break;
                case 4:q=next;break;
                case 5:q=last*5+next;break;
                case 6:q=later;break;
                case 7:q=early;break;
                case 8:q=early*5+later;break;
                case 9:q=next*5+later;break;
                case 10:q=(i/2)%7;break;
                case 11:q=p.adj[pos[i]].size()-1;break;
                case 12:q=(nx[i]>=0?nx[i]-i:0);break;
                case 13:g=last&3;q=d[i]*5+next;break;
                case 14:g=next&3;q=d[i]*5+last;break;
                case 15:g=later&3;q=last*5+d[i];break;
                case 16:g=d[i];q=left[i]*5+later;break;
                default:g=d[i];q=right[i]*5+early;break;
            }
            state[i]=g*sub+q%sub;
        }
        state[n]=0;
        auto t=s.compile(p,pos,d,state,Q);
        s.emit(t,state);
        if(t.prog.cost()<out.cost())out=move(t.prog);
    }
    (void)kind;
    return out;
}

// The last chronological write to any cell is unobserved. Until a chosen
// rule is reused at a nonfinal visit, its output color is free.
struct WildCompile {
    FlatCompile map;
    int64_t attempts=0,entries=0,unobserved=0,reused=0,bound=0;
    uint64_t noise=0xcd7a4032c8e9bd21ULL;
    int tremble(int k) {
        noise^=noise<<13;noise^=noise>>7;noise^=noise<<17;return int(noise%k);
    }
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
                    for(int j=by_signature[f],count=0;j>=0&&count++<14;j=all_next[j]){
                        const auto& r=a.rules[j];
                        if(style==1&&r.a!=0)continue;
                        int value=previous_quality(i,v,previous,r.q,r.c)*4-(r.a<0?0:1);
                        if constexpr(WILD_FUZZ>0)value+=tremble(WILD_FUZZ);
                        if(value>ms){id=j;ms=value;}
                    }
                }
            }
            if(id>=0){
                ++reused;a.initial[v]=a.rules[id].c;next=a.rules[id].q;continue;
            }
            int least=int(min_element(load.begin(),load.end())-load.begin()),opt=least,ms=INT_MIN;
            auto visit_q=[&](int q){
                const int slack=load[q]-load[least];
                if(slack>(style==4?3:2))return;
                int value=previous_quality(i,v,previous,q,load[q])-5*slack+(q==next);
                if(value>ms||(value==ms&&q<opt)){ms=value;opt=q;}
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
    if constexpr(WILD_STYLE>=0) {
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
            for(int off:{0,-1,1,-2,2,-3,3,-5,5}){
                if constexpr(WILD_HYBRID>0){
                    if(r%3==0){
                        const int q=mid+off;
                        if(q>=2&&q<=qmax&&q+1<best.cost()&&Clock::now()<cap)
                            compile_keep(best,q,4+(r/3)%2);
                    }else cand(mid+off);
                }else cand(mid+off);
            }
        }
        if(AHC056_TRACE)cerr<<"WILD "<<old<<' '<<best.cost()<<' '<<w.attempts<<' '<<w.entries<<' '
            <<w.unobserved<<' '<<w.reused<<' '<<w.bound<<'\n';
        exercised(p,best,false);
    }
    if constexpr(PATCH_MODE>0||CTX_MODE>0){
        const auto cap=min(begin+chrono::milliseconds(1550),Clock::now()+chrono::milliseconds(PATCH_MS));
        const int old=best.cost();
        RoutePatch a;
        if constexpr(CTX_MODE>0){
            retain(context_search(p,best,PATCH_MODE>0?min(cap,Clock::now()+chrono::milliseconds(PATCH_MS*2/7)):cap,CTX_MODE));
        }
        if constexpr(PATCH_MODE>0)retain(a.solve(p,best,work,dist,qmax,cap,PATCH_MODE));
        if(AHC056_TRACE)cerr<<"PATCH "<<old<<' '<<best.cost()<<' '<<a.trials<<' '<<a.changed<<' '<<a.accepted<<' '<<a.lower<<' '<<a.touches<<'\n';
    }
    if constexpr(STATE_MODE>=0) {
        const auto cap=min(begin+chrono::milliseconds(1520),Clock::now()+chrono::milliseconds(STATE_MS));
        const int old=best.cost();
        StateSearch search(p.t);
        if constexpr(STATE_MODE>0)retain(search.improve(p,best,cap,STATE_MODE));
        if(AHC056_TRACE)cerr<<"STATE "<<old<<' '<<best.cost()<<' '<<search.trials<<' '<<search.active<<' '
            <<search.reloc<<' '<<search.narrow<<' '<<search.windows<<'\n';
    }
    if constexpr(JOINT_MODE>=0) {
        const int seed_base=78340,old=best.cost(),middle=best.Q;
        const auto cap=min(begin+chrono::milliseconds(1520),Clock::now()+chrono::milliseconds(JOINT_MS));
        vector<vector<int>> back;
        for(int i=0;i+1<p.k;++i)back.push_back(graph_bfs(p.adj,p.stops[i]).distance);
        JointCompiler joint(p.t);
        int accepted=0,tries=0,ties=0;
        for(int z=0;Clock::now()<cap;++z){
            int diffs[]={0,-1,1,-2,2,-3,3,-4,4,-5,5,-6,6,7,-7};
            const int q=middle+diffs[(z/4)%15];
            if(q<2||q>qmax||q+1>=best.cost())continue;
            if constexpr(JOINT_MODE==0){
                p.reroute(dist,800000+z/7,true);++ties;
                if(z%2)compile_keep(best,q,4);
                else compile_keep(best,q,5);
            }else{
                int ext=0;
                const int slack=p.t-len;
                if constexpr(JOINT_MODE>=2){
                    if(z%5!=0)ext=(slack*(z%4==0?90:JOINT_RATIO)/100)&~1;
                }
                if constexpr(JOINT_MODE==3){
                    if(z%5==0){p.reroute(dist,800000+z,true);compile_keep(best,q,4);++ties;continue;}
                }
                auto proposal=joint.compile(p,back,q,seed_base+z,ext,z%4,cap);
                if(proposal.initial.empty())break;
                ++tries;
                if(proposal.cost()<best.cost()){
                    exercised(p,proposal,false);
                    best=std::move(proposal);++accepted;
                }
            }
        }
        if(AHC056_TRACE)cerr<<"JOINT "<<old<<' '<<best.cost()<<' '<<tries<<' '<<accepted<<' '<<ties<<' '
            <<joint.rows<<' '<<joint.reused<<' '<<joint.detours<<'\n';
    }
    if constexpr(LATE_MODE>=0){
        vector<int> pos,d;
        const auto base=exercised(p,best,false,&pos,&d);
        p.positions.swap(pos);p.dirs.swap(d);
        const auto late=min(begin+chrono::milliseconds(1520),Clock::now()+chrono::milliseconds(LATE_MS));
        const int middle=best.Q;
        const int old=best.cost();
        PaletteCompile fresh(len);
        int attempts=0,ties=0;
        auto try_on=[&](int q,int mode){
            if(q<2||q>qmax||q+1>=best.cost()||Clock::now()>=late)return;
            if(mode>=0)retain(fresh.compile(p,q,mode));
            else compile_keep(best,q,-mode);
            ++attempts;
        };
        for(int offset=0;offset<qmax&&Clock::now()<late;++offset){
            if(LATE_VARIANT==1&&offset>10)break;
            for(int q:{middle-offset,middle+offset}){
                if(offset==0&&q==middle&&attempts)continue;
                if constexpr(LATE_MODE==0){try_on(q,-4);try_on(q,-5);}
                else try_on(q,LATE_MODE);
            }
        }
        if constexpr(LATE_VARIANT!=1)for(int b=0;b<100000&&Clock::now()<late;++b){
            p.reroute(dist,800000+b,true);
            ++ties;
            for(int off:{0,-1,1,-2,2,-3,3,-4,4}){
                const int q=middle+off;
                if constexpr(LATE_MODE==0){try_on(q,-4);try_on(q,-5);}
                else if constexpr(LATE_VARIANT==2){try_on(q,-4);try_on(q,LATE_MODE);}
                else try_on(q,LATE_MODE);
            }
        }
        if(AHC056_TRACE)cerr<<"PAL "<<old<<' '<<best.cost()<<' '<<attempts<<' '<<ties<<' '
            <<fresh.entries<<' '<<fresh.directed<<' '<<fresh.bridges<<' '<<fresh.holes<<'\n';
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
int main(){return solve056(Clock::now());}
