#pragma GCC optimize("O3")
#include <bits/stdc++.h>
// Inlined library/masked-bfs-workspace.hpp (MIT, own repository).
#ifndef AHC_MASKED_BFS_WORKSPACE_HPP
#define AHC_MASKED_BFS_WORKSPACE_HPP
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <vector>

// Reuse storage for repeated unweighted searches on integer vertex IDs.
// graph[v] may be any iterable adjacency range, allow(v) tests the current mask.
// A run does no allocation or O(node_count) clear, except stamp wraparound.
class MaskedBfsWorkspace {
  std::vector<uint32_t> stamp;
  std::vector<int> dist, bfs_parent, queue;
  uint32_t now = 0;

public:
  explicit MaskedBfsWorkspace(int n)
      : stamp(n), dist(n), bfs_parent(n), queue(n) { assert(n >= 0); }

  template<class Graph,class Allow>
  void run(const Graph& graph, int start, Allow allow) {
    assert(0 <= start && start < int(queue.size()));
    if (++now == 0) {
      std::fill(stamp.begin(), stamp.end(), 0);
      now = 1;
    }
    if (!allow(start)) return;
    int end = 0;
    queue[end++] = start;stamp[start] = now;dist[start] = 0;bfs_parent[start] = start;
    for (int head = 0; head < end; ++head) {
      int v = queue[head];
      for (int u : graph[v])
        if (stamp[u] != now && allow(u)) {
          queue[end++] = u;stamp[u] = now;dist[u] = dist[v] + 1;bfs_parent[u] = v;
        }
    }
  }

  int distance(int v) const { return now && stamp[v] == now ? dist[v] : -1; }
  int parent(int v) const { return now && stamp[v] == now ? bfs_parent[v] : -1; }
};
#endif

using namespace std;
#ifndef AHC054_PLAN
#define AHC054_PLAN 2
#endif
#ifndef AHC054_SPURS
#define AHC054_SPURS 2
#endif
namespace {
using Clock=chrono::steady_clock;
struct Problem{
  int n,start,goal;
  vector<char> empty;
  vector<vector<int>> adj;
  mt19937 rng{54107};
  void read(){
    int ti,tj;cin>>n>>ti>>tj;start=n/2;goal=n*ti+tj;
    empty.resize(n*n);adj.resize(n*n);
    constexpr int dy[]={-1,1,0,0},dx[]={0,0,-1,1};
    for(int y=0;y<n;++y){
      string s;cin>>s;
      for(int x=0;x<n;++x){
        int p=y*n+x;empty[p]=s[x]=='.';
        for(int i=0;i<4;++i){
          int yy=y+dy[i],xx=x+dx[i];
          if(0<=yy&&yy<n&&0<=xx&&xx<n)adj[p].push_back(yy*n+xx);
        }
      }
    }
  }
  vector<int> route(int pos,const MaskedBfsWorkspace& bfs) const {
    if(bfs.distance(pos)<0)return {};
    vector<int> p{pos};
    while(p.back()!=goal)p.push_back(bfs.parent(p.back()));
    return p;
  }
  vector<int> trail(Clock::time_point cutoff){
    MaskedBfsWorkspace bfs(n*n);
    bfs.run(adj,goal,[&](int v){return empty[v];});
    auto best=route(start,bfs);assert(!best.empty());
    if(AHC054_PLAN<2)return best;
    for(int epoch=0;epoch<(AHC054_SPURS==1?60:30)&&Clock::now()<cutoff;++epoch){
      auto permitted=empty;
      vector<int> current{start};
      int tail=start, heading=-1;
      const bool reverse=epoch%3==1;
      const int target=reverse?start:goal;
      if(reverse)current[0]=tail=goal;
      while(tail!=target&&Clock::now()<cutoff){
        vector<int> options;
        for(int v:adj[tail])if(permitted[v])options.push_back(v);
        if(find(options.begin(),options.end(),target)!=options.end()){
          current.push_back(target);tail=target;break;
        }
        permitted[tail]=false;
        for(int v:options)permitted[v]=false;
        bfs.run(adj,target,[&](int v){return permitted[v];});
        int pick=-1, best_q=INT_MIN;
        for(int v:options){
          int shortest=INT_MAX,degree=0;
          for(int u:adj[v])if(int d=bfs.distance(u);d>=0){
            shortest=min(shortest,1+d);++degree;
          }
          if(!degree)continue;
          const int straight=(v-tail)==heading;
          const int score = (epoch%4==0?11:6)*shortest - 18*degree
              +(epoch%4<2?40:-5)*straight+int(rng()%78);
          if(score>best_q){best_q=score;pick=v;}
        }
        if(pick<0)break;
        heading=pick-tail;tail=pick;permitted[tail]=true;
        current.push_back(tail);
      }
      if(tail==target&&current.size()>best.size()){
        if(reverse)ranges::reverse(current);
        best=move(current);
      }
    }
    return best;
  }
  void spurs(const vector<int>& spine,vector<char>& saved)const{
    // Protect a single spine attachment, then grow an induced blind side
    // path which never touches any other cell of the growing forest.
    vector<int> order=spine;
    for(int v:order){
      if(v==goal)continue;
      vector<int> best;
      for(int u:adj[v])if(empty[u]&&!saved[u]){
        int count=0;for(int w:adj[u])count+=saved[w];
        if(count!=1)continue;
        vector<char> occupied=saved;
        vector<int> chain{u};occupied[u]=true;
        int prev=v;
        bool bent=false;
        while(chain.size()<15){
          const int tail=chain.back();
          int next=-1,utility=-1;
          for(int q:adj[tail])if(empty[q]&&!occupied[q]){
            int degree=0,exits=0;
            for(int z:adj[q]){
              degree+=occupied[z];
              exits+=empty[z]&&!occupied[z];
            }
            if(degree!=1)continue;
            // Prefer a bend to make cells beyond discovery rays, then room.
            int val=10*exits+17*((q-tail)!=(tail-prev)&&!bent);
            if(val>utility){utility=val;next=q;}
          }
          if(next<0)break;
          bent|=(next-tail)!=(tail-prev);
          prev=tail;occupied[next]=true;chain.push_back(next);
        }
        if(bent&&chain.size()>=4&&chain.size()>best.size())best=move(chain);
      }
      for(int v:best)saved[v]=true;
    }
  }

};
}
namespace {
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
static vector<int> flat_trail(Problem& p,Clock::time_point cutoff,int epochs=30,vector<vector<int>>* alternatives=nullptr) {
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
    if(tail==target){
      if(reverse)ranges::reverse(current);
      if(alternatives)alternatives->push_back(current);
      if(current.size()>best.size())best=current;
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
#ifndef AHC054_FAST_REPLAY
#define AHC054_FAST_REPLAY 1
#endif
#ifndef AHC054_REPLAY_STATS
#define AHC054_REPLAY_STATS 0
#endif
struct Fictional {
  static constexpr int CAP=42*42;
  const Problem& p;
  int w,area,start,goal;
  int16_t dist[CAP],q[CAP],blocked[CAP],pad[CAP];
  char known[CAP],open[CAP],ray_done[CAP];
  long long visits=0,ray_visits=0;
  array<int,4> delta;
  explicit Fictional(const Problem& p):p(p),w(p.n+2),area(w*w),delta{-w,w,-1,1} {
    for(int u=0;u<p.n*p.n;++u)pad[u]=(u/p.n+1)*w+(u%p.n+1);
    start=pad[p.start];goal=pad[p.goal];
  }
  void from(int dest,int source=-1) {
    memcpy(dist,blocked,area*sizeof(dist[0]));
    dist[dest]=0;q[0]=dest;
    int tail=1;
    for(int i=0;i<tail;++i) {
      int v=q[i],d=dist[v]+1;
      if(v==source)break;
      if constexpr(AHC054_REPLAY_STATS)++visits;
#define AHC054_FIC(z) if(dist[z]==-1){dist[z]=d;q[tail++]=z;}
      AHC054_FIC(v-w) AHC054_FIC(v+w) AHC054_FIC(v-1) AHC054_FIC(v+1)
#undef AHC054_FIC
    }
  }
  struct MotionTrace {vector<int> seen_at,position,target,cursor;};
  struct Checkpoint {int turn=-1,pos=-1,goal=-1,ptr=-1; vector<char> public_cells;};
  int evaluate(const vector<char>& cells,const vector<int>& order,Clock::time_point deadline,
               const vector<char>* initial=nullptr,int initial_pos=-1,int initial_target=-1,
               Checkpoint* snapshot=nullptr,int at_step=-1,bool fast=AHC054_FAST_REPLAY,MotionTrace* trace=nullptr,int cursor=0) {
    fill_n(known,area,3);fill_n(blocked,area,-2);fill_n(open,area,0);
    for(int i=0;i<p.n*p.n;++i){known[pad[i]]=0;blocked[pad[i]]=-1;open[pad[i]]=cells[i];}
    known[start]=1;
    if(fast)fill_n(ray_done,area,0);
    int pos=start,target=-1,at=cursor;
    if(trace){trace->seen_at.assign(area,INT_MAX);trace->seen_at[start]=-1;}
    if(initial){
      pos=pad[initial_pos];target=initial_target>=0?pad[initial_target]:-1;
      for(int i=0;i<p.n*p.n;++i){
        known[pad[i]]=(*initial)[i];
        if((*initial)[i]==2)blocked[pad[i]]=-2;
        if((*initial)[i])assert(cells[i]==((*initial)[i]==1));
      }
      if(target>=0)from(target,fast?pos:-1);
    }
    for(int step=0;step<60000;++step) {
      if(pos==goal)return step;
      if(snapshot&&step==at_step){
        snapshot->turn=step;snapshot->ptr=at;
        for(int i=0;i<p.n*p.n;++i){
          if(pad[i]==pos)snapshot->pos=i;
          if(pad[i]==target)snapshot->goal=i;
          snapshot->public_cells.push_back(known[pad[i]]);
        }
      }
      if(step%64==0&&Clock::now()>=deadline)return -1;
      bool changed=false;
      if(trace){trace->position.push_back(pos);trace->target.push_back(target);trace->cursor.push_back(at);}
      if(!fast||!ray_done[pos]){
        ray_done[pos]=1;
        for(int dv:delta)for(int u=pos+dv;known[u]!=3;u+=dv) {
          if constexpr(AHC054_REPLAY_STATS)++ray_visits;
          if(trace&&trace->seen_at[u]==INT_MAX)trace->seen_at[u]=step;
          if(open[u])known[u]=1;
          else {if(known[u]!=2){changed=true;known[u]=2;blocked[u]=-2;}break;}
        }
      }
      if(known[goal]){
        if(changed||target!=goal){target=goal;from(target,fast?pos:-1);}
      } else {
        if(changed&&target>=0&&(!fast||!known[target]))from(target,fast?pos:-1);
        if(target<0||known[target]||dist[pos]<0) {
          from(pos);
          while(at<int(order.size())&&(known[pad[order[at]]]||dist[pad[order[at]]]<0))++at;
          if(at==int(order.size()))return -2;
          target=pad[order[at++]];from(target,fast?pos:-1);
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
#ifndef AHC054_VARIANT
#define AHC054_VARIANT 0
#endif
#ifndef AHC054_PORT_MS
#define AHC054_PORT_MS 1100
#endif
#ifndef AHC054_WORK
#define AHC054_WORK 40
#endif
// Research variants: 0 expanded identical-shape portfolio,
// 1 residual paired branches, 2 matched far-tip branches, 3 dynamic suffix (separate).
#ifndef AHC054_SPLICE
#define AHC054_SPLICE 1
#endif
#ifndef AHC054_EPOCHS
#define AHC054_EPOCHS 30
#endif
#ifndef AHC054_SPLICE_KEEP
#define AHC054_SPLICE_KEEP 12
#endif
#ifndef AHC054_RISK
#define AHC054_RISK 0
#endif
#ifndef AHC054_TIME_SPLICE
#define AHC054_TIME_SPLICE 72
#endif
#ifndef AHC054_SPLICE_STATS
#define AHC054_SPLICE_STATS 0
#endif
#ifndef AHC054_LAYER
#define AHC054_LAYER 0
#endif
#ifndef AHC054_SPLICE_CONFIRM
#define AHC054_SPLICE_CONFIRM 0
#endif
namespace splice54{
using Path=vector<int>;
constexpr int INF=2000;
struct Range{int lo=INF,hi=-1,at=-1;};
Range join(Range a,Range b){return {min(a.lo,b.lo),max(a.hi,b.hi),-1};}
bool permits(Range q,int l,int r){return q.lo>=l&&q.hi<=r;}
struct Span{int a,b,l,r; bool operator==(const Span&)const=default;};
struct Touch{
    vector<int> at,donorAt;
    vector<Range> room;
    vector<vector<Range>> table;
    Touch(const Problem&p,const Path& full,const Path& donor):at(p.n*p.n,-1),room(donor.size()){
        for(int i=0;i<int(full.size());++i)at[full[i]]=i;
        for(int i=0;i<int(donor.size());++i){
            const int v=donor[i];auto &t=room[i];t.at=at[v];
            for(int u:p.adj[v])if(at[u]>=0)t.lo=min(t.lo,at[u]),t.hi=max(t.hi,at[u]);
            if(t.at>=0){t.lo=min(t.lo,t.at);t.hi=max(t.hi,t.at);donorAt.push_back(i);}
        }
        table.push_back(room);
        for(int k=1;(1<<k)<=int(room.size());++k){
            table.emplace_back(room.size()-(1<<k)+1);
            for(int l=0;l<int(table.back().size());++l)table[k][l]=join(table[k-1][l],table[k-1][l+(1<<(k-1))]);
        }
    }
    bool fast(Span s)const {
        const auto[a,b,l,r]=s;
        int m=abs(r-l),u=l<r?1:-1;
        if(a>=b||m<2)return false;
        if(m==2)return permits(room[l+u],a,b)&&room[l+u].at!=a&&room[l+u].at!=b;
        if(!permits(room[l+u],a,b-1)||!permits(room[r-u],a+1,b))return false;
        if(m<=3)return true;
        int f=min(l,r)+2,t=max(l,r)-2,k=bit_width(unsigned(t-f+1))-1;
        return permits(join(table[k][f],table[k][t-(1<<k)+1]),a+1,b-1);
    }
    bool slow(const Problem&p,const Path& donor,Span s)const {
        const auto[a,b,l,r]=s;
        if(a>=b||abs(r-l)<2)return false;
        const int u=l<r?1:-1;
        for(int i=l+u;i!=r;i+=u){
            const int v=donor[i];
            if(at[v]>=0&&(at[v]<=a||at[v]>=b))return false;
            for(int w:p.adj[v])if(at[w]>=0&&(at[w]<=a||at[w]>=b)){
                if(!(i==l+u&&at[w]==a)&&!(i==r-u&&at[w]==b))return false;
            }
        }
        return true;
    }
};
struct Stats{int spans=0,valid=0,created=0,extra=0,used=0,chosen=0,early=0,late=0,stand=0,score=0;};
Stats st;
Path inject(const Path& p,const Path& donor,Span s){
    const auto [a,b,l,r]=s;int u=l<r?1:-1;Path q(p.begin(),p.begin()+a+1);
    for(int i=l+u;i!=r;i+=u)q.push_back(donor[i]);
    q.insert(q.end(),p.begin()+b,p.end());return q;
}
bool induced(const Problem&p,const Path& q){
    vector<int> visited(p.n*p.n,-1);
    if(q.empty()||q.front()!=p.start||q.back()!=p.goal)return false;
    for(int i=0;i<int(q.size());++i){
        int v=q[i];if(visited[v]>=0||!p.empty[v])return false;
        int c=0;for(int x:p.adj[v])if(visited[x]>=0){++c;if(visited[x]!=i-1)return false;}
        if(c!=(i!=0))return false;
        visited[v]=i;
    }
    return true;
}
uint64_t path_hash(const Path&p){
    uint64_t h=1;for(int v:p)h=h*1000000007U+v+1;return h;
}
int gate_field(const Problem&p,const Path&q){
    vector<int> id(p.n*p.n,-1);
    for(int i=0;i<int(q.size());++i)id[q[i]]=i;
    int shadow=q.size(),g=0;
    for(int d:{1,p.n,-1,-p.n})for(int v=p.goal+d,prev=p.goal;
        0<=v&&v<int(id.size())&&abs(v/p.n-prev/p.n)+abs(v%p.n-prev%p.n)==1;prev=v,v+=d){
        if(id[v]<0)break;
        shadow=min(shadow,id[v]);
    }
    for(int v=0;v<int(id.size());++v)if(id[v]<0){
        int a=INF,b=-1;
        for(int u:p.adj[v])if(id[u]>=0)a=min(a,id[u]),b=max(b,id[u]);
        if(b-a>=max(12,int(q.size()/8)))g+=b-a;
    }
    return min(g,35000)/4+shadow*8+int(q.size())*7;
}
struct Family{Path q;int rnk,k,d;uint64_t signature;int type=0;};
struct Trial{
    int rank,i,j;Span span;
    auto key()const{return tuple(rank,i,j,span.a,span.b,span.l,span.r);}
};
vector<Family> combine(const Problem& p,const Path& longest,const vector<Path>& input,Clock::time_point end,bool fast=true){
    vector<Path> basis{longest};
    unordered_set<uint64_t> originals;
    for(auto& q:input)originals.insert(path_hash(q));
    originals.insert(path_hash(longest));
    vector<int> ix(input.size());iota(ix.begin(),ix.end(),0);
    stable_sort(ix.begin(),ix.end(),[&](int a,int b){return input[a].size()>input[b].size();});
    vector<vector<char>> sig;
    vector<char> m(p.n*p.n);for(int v:longest)m[v]=1;
    sig.push_back(m);
    for(int i:ix){
        const auto& q=input[i];if(q.size()*100<longest.size()*74||basis.size()>=9)break;
        fill(m.begin(),m.end(),0);for(int v:q)m[v]=1;
        bool good=true;
        for(const auto&s:sig){int dif=0;for(int j=0;j<int(m.size());++j)dif+=m[j]!=s[j];
            if(dif*8<int(longest.size())){good=false;break;}}
        if(good){sig.push_back(m);basis.push_back(q);}
    }
    vector<Trial> offers;
    for(int i=0;i<int(basis.size())&&Clock::now()<end;++i)for(int j=0;j<int(basis.size())&&Clock::now()<end;++j){
        if(i==j)continue;
        const auto& full=basis[i];const auto& donor=basis[j];Touch t(p,full,donor);
        int K=t.donorAt.size();
        for(int k=0;k<K;++k)for(int h=k+1;h<min(K,k+19);++h){
            int l=t.donorAt[k],r=t.donorAt[h],a=t.room[l].at,b=t.room[r].at;
            if(a>b)swap(a,b),swap(l,r);
            const int gone=b-a,in=abs(r-l),delta=in-gone,sz=int(full.size())+delta;
            if(gone<8||in<6||sz*100<int(longest.size())*73||abs(delta)<3
                ||(a==0&&b+1==int(full.size())))continue;
            ++st.spans;Span s{a,b,l,r};
            if(!(fast?t.fast(s):t.slow(p,donor,s)))continue;
            ++st.valid;
            const int rank=3*delta+2*min(in,gone)+((a*3+b*5+j*53)%91);
            offers.push_back({rank,i,j,s});
        }
    }
    int keep=min<int>(offers.size(),144);
    partial_sort(offers.begin(),offers.begin()+keep,offers.end(),[](const auto&a,const auto&b){return a.key()>b.key();});
    vector<Family> family;
    for(int i=0;i<keep&&Clock::now()<end;++i){
        const auto& z=offers[i];auto q=inject(basis[z.i],basis[z.j],z.span);auto h=path_hash(q);
        if(!originals.insert(h).second)continue;
        assert(induced(p,q));++st.created;
        int rank=gate_field(p,q)+2*z.rank;
        family.push_back({move(q),rank,z.span.a,z.span.b-z.span.a,h});
    }
    stable_sort(family.begin(),family.end(),[](auto&a,auto&b){return a.rnk>b.rnk;});
    vector<Family> win;vector<vector<char>> fs;
    for(auto& a:family){
        fill(m.begin(),m.end(),0);for(int v:a.q)m[v]=1;
        bool help=true;
        for(const auto&u:fs){
            int delta=0;for(int j=0;j<int(m.size());++j)delta+=m[j]!=u[j];
            if(delta*18<int(longest.size())){help=false;break;}
        }
        if(!help)continue;
        fs.push_back(m);win.push_back(move(a));
        if(win.size()>=AHC054_SPLICE_KEEP)break;
    }
    return win;
}
}

namespace residual54{
using namespace splice54;
struct Search{
    static constexpr int MAX=42*42;
    const Problem& p;
    int w,n;
    int16_t initial[MAX],mask[MAX],dd[MAX],q[MAX];
    int pad[MAX],rev[MAX];
    mt19937 rng{645192};
    explicit Search(const Problem& p):p(p),w(p.n+2),n(w*w){
        fill_n(initial,n,-2);
        for(int v=0;v<p.n*p.n;++v){pad[v]=(v/p.n+1)*w+v%p.n+1;rev[pad[v]]=v;if(p.empty[v])initial[pad[v]]=-1;}
    }
    void bfs(int g){
        memcpy(dd,mask,n*sizeof(*dd));dd[g]=0;q[0]=g;int back=1;
        for(int k=0;k<back;++k){
            const int x=q[k],d=dd[x]+1;
#define AHC054_RES(v) if(dd[v]==-1){dd[v]=d;q[back++]=v;}
            AHC054_RES(x-w) AHC054_RES(x+w) AHC054_RES(x-1) AHC054_RES(x+1)
#undef AHC054_RES
        }
    }
    Path grow(const Path& path,int a,int b,int style,Clock::time_point end) {
        const bool reverse=style&1;
        const int dest=pad[path[reverse?a:b]];
        int pos=pad[path[reverse?b:a]],old=-1;
        const array<int,4> delta={-w,w,-1,1};
        memcpy(mask,initial,n*sizeof(*mask));
        for(int j=0;j<int(path.size());++j)if(j<a||j>b){
            int v=pad[path[j]];mask[v]=-2;for(int d:delta)mask[v+d]=-2;
        }
        mask[pos]=mask[dest]=-1;
        Path route{rev[pos]};
        while(pos!=dest){
            if((route.size()&15)==0&&Clock::now()>=end)return {};
            int opt[4],sz=0;
            for(int d:delta)if(mask[pos+d]==-1)opt[sz++]=pos+d;
            if(find(opt,opt+sz,dest)!=opt+sz){route.push_back(rev[dest]);pos=dest;break;}
            mask[pos]=-2;
            for(int k=0;k<sz;++k)mask[opt[k]]=-2;
            bfs(dest);
            int best=-1,key=INT_MIN;
            for(int k=0;k<sz;++k){
                const int v=opt[k];int shortest=INT_MAX,c=0;
                for(int d:delta)if(dd[v+d]>=0){++c;shortest=min(shortest,int(dd[v+d]));}
                if(!c)continue;
                int z=(style%4<2?8:14)*shortest-18*c
                    +(style%3==1?28:-6)*(v-pos==pos-old)+int(rng()%87);
                if(z>key)key=z,best=v;
            }
            if(best<0)return {};
            old=pos;pos=best;route.push_back(rev[pos]);mask[pos]=-1;
        }
        if(reverse)ranges::reverse(route);
        assert(route.front()==path[a]&&route.back()==path[b]);return route;
    }
};
vector<Family> find_paths(const Problem& p,const Path& base,const vector<Path>& input,Clock::time_point end){
    vector<const Path*> sources{&base};
    vector<const Path*> order;
    for(const auto& q:input)if(q.size()>=base.size()*0.84)order.push_back(&q);
    stable_sort(order.begin(),order.end(),[](auto*x,auto*y){return x->size()>y->size();});
    unordered_set<uint64_t> seen{path_hash(base)};
    for(const auto *q:order)if(seen.insert(path_hash(*q)).second){
        sources.push_back(q);if(sources.size()==4)break;
    }
    Search S(p);
    for(const auto& q:input)seen.insert(path_hash(q));
    struct Pair{int i,j,score;};
    vector<vector<Pair>> choices;
    for(const auto* p0:sources){
        int s=p0->size();
        vector<Pair> b;
        if(s<15){choices.push_back({});continue;}
        for(int i=0;i+10<s;i+=max(1,s/70))for(int k:{12,24,37,59,85,129,179,235,350}){
            int j=i+k+(i%7);if(j>=s)continue;
            const int dx=abs((*p0)[i]%p.n-(*p0)[j]%p.n),dy=abs((*p0)[i]/p.n-(*p0)[j]/p.n);
            const int near=dx+dy;
            if(near<3)continue;
            int val=6*min(j-i,180)-5*near+int(S.rng()%440);
            if(i>int(s*0.8))val-=140;
            b.push_back({i,j,val});
        }
        stable_sort(b.begin(),b.end(),[](auto&a,auto&b){return a.score>b.score;});
        choices.push_back(move(b));
    }
    vector<Family> found;
    for(int trial=0;trial<100&&Clock::now()<end;++trial){
        int r=trial%sources.size();auto &tot=choices[r];
        if(tot.empty())continue;
        int i=(trial/sources.size()*7)%max(1,min(int(tot.size()),75));
        const auto [a,b,y]=tot[i];const auto& src=*sources[r];++st.extra;
        auto q=S.grow(src,a,b,trial,end);
        if(q.empty())continue;
        const auto route=inject(src,q,{a,b,0,int(q.size())-1});
        if(route.size()*100<base.size()*76)continue;
        auto h=path_hash(route);
        if(!seen.insert(h).second)continue;
        assert(induced(p,route));
        int rank=gate_field(p,route)+2*y+int(q.size())*5;
        found.push_back({route,rank,a,b-a,h,1});
    }
    stable_sort(found.begin(),found.end(),[](auto&a,auto&b){return a.rnk>b.rnk;});
    if(found.size()>AHC054_SPLICE_KEEP)found.resize(AHC054_SPLICE_KEEP);
    return found;
}
}

#ifndef AHC054_TAPES
#define AHC054_TAPES 24
#endif
namespace fold54 {
struct Report {int possible=0,near=0,pairs=0,trials=0,simulations=0,selected=0,length=0,detour=0;};
struct Pair {
  vector<int> left,right;
  int anchor_l=-1,anchor_r=-1,wall=-1,md=0,key=-1;
};
int md(const Problem& p,int v,int u){return abs(v/p.n-u/p.n)+abs(v%p.n-u%p.n);}
bool attached(const Problem& p,vector<char>& graph,const vector<int>& track,int at,bool add) {
  int used=0;
  if(add){
    for(int v:track){
      int count=0;
      for(int u:p.adj[v])count+=graph[u];
      if(!p.empty[v]||graph[v]||count!=1||(used==0&&find(p.adj[v].begin(),p.adj[v].end(),at)==p.adj[v].end()))break;
      graph[v]=1;++used;
    }
    if(used==int(track.size()))return used>0;
  }else used=track.size();
  for(int i=0;i<used;++i)graph[track[i]]=0;
  return false;
}
bool tree(const Problem& p,const vector<char>& cells,int spine_length){
  vector<int> d(p.n*p.n,-1),q{p.start};
  d[p.start]=0;int twice=0;
  for(size_t t=0;t<q.size();++t){
    int v=q[t];if(!p.empty[v]||!cells[v])return false;
    for(int u:p.adj[v])if(cells[u]){
      ++twice;
      if(d[u]<0){d[u]=d[v]+1;q.push_back(u);}
    }
  }
  return q.size()==size_t(count(cells.begin(),cells.end(),1))&&twice==2*(int(q.size())-1)&&d[p.goal]==spine_length;
}
Pair build_pair(const Problem& p,const vector<int>& spine,vector<char>& layout,
                int style,bool nearby,Report& met) {
  const int n=p.n*p.n,len=spine.size();
  vector<int> dist(n,-1),prev(n,-1),owner(n,-1),sp_at(n,-1),q,ports;
  vector<char> touching(n);
  for(int i=0;i<len;++i)sp_at[spine[i]]=i;
  for(int v=0;v<n;++v)if(layout[v])for(int u:p.adj[v])++touching[u];
  int period[]={5,8,12,17,3,23};
  const int s=period[style%6], phase=(style/6+3*style)%s;
  const int first=min(len/5,15);
  for(int v=0;v<n;++v)if(p.empty[v]&&!layout[v]&&touching[v]==1){
    int a=-1;
    for(int u:p.adj[v])if(layout[u])a=sp_at[u];
    if(a<0||a>=len-1||(a+phase)%s>=(style%3==2?2:1))continue;
    if(style%4==2&&a>len*4/5)continue;
    if(style%4==1&&a<first/2)continue;
    ports.push_back(v);owner[v]=a;dist[v]=1;
  }
  mt19937 mix(540013+style*7919+int(layout.size()));
  shuffle(ports.begin(),ports.end(),mix);
  q=ports;
  constexpr int lim=40;
  for(size_t i=0;i<q.size();++i){
    const int v=q[i];
    if(dist[v]>=lim)continue;
    for(int u:p.adj[v])if(p.empty[u]&&!layout[u]&&touching[u]==0&&dist[u]<0){
      dist[u]=dist[v]+1;prev[u]=v;owner[u]=owner[v];q.push_back(u);
    }
  }
  auto route=[&](int v){
    vector<int> pt;
    for(;v!=-1;v=prev[v])pt.push_back(v);
    reverse(pt.begin(),pt.end());return pt;
  };
  vector<array<int,5>> choices;
  auto propose=[&](int v,int u,int block,bool is_near){
    if(v==u||dist[v]<3||dist[u]<3||owner[v]==owner[u])return;
    const int a=min(owner[v],owner[u]),b=max(owner[v],owner[u]),space=dist[v]+dist[u];
    if(b-a<max(34,len/7)||a>len*3/4||(style%4==3&&b>=len*9/10))return;
    ++met.possible;if(is_near)++met.near;
    int shade=0;
    if(block>=0)for(int x:p.adj[block])shade+=!layout[x]&&touching[x]==0;
    int worth=4*space+2*(b-a)+3*shade+int(mix()%70);
    if(style%3==1)worth+=6*min(dist[v],dist[u])-a;
    if(style%3==2)worth+=(b-a)/2+space;
    choices.push_back({worth,v,u,block,b-a});
  };
  if(nearby) {
    // O(grid): an unused cell is the common, still opaque, direction
    // between the ends. Not assumed to be an empty cell in the physical maze.
    for(int b=0;b<n;++b)if(!layout[b]){
      int x[4],cnt=0;
      for(int v:p.adj[b])if(dist[v]>=3)x[cnt++]=v;
      for(int i=0;i<cnt;++i)for(int j=i+1;j<cnt;++j)propose(x[i],x[j],b,true);
    }
    // Same qualitative constraint, wider 3–6 Manhattan aperture.
    if(style%3>0 && choices.size()<80){
      for(int v:q)if(dist[v]>=3){
        int y=v/p.n,x=v%p.n;
        for(int dy=0;dy<=5;++dy)for(int dx=-5;dx<=5;++dx)
          if((dy!=0||dx>0)&&abs(dx)+dy>=3&&abs(dx)+dy<=5&&0<=x+dx&&x+dx<p.n&&y+dy<p.n){
            int u=(y+dy)*p.n+x+dx;
            propose(v,u,-1,true);
          }
      }
    }
  }else if(q.size()>2) {
    for(int i=0;i<max(128,int(q.size()));++i){
      int u=q[mix()%q.size()],v=q[mix()%q.size()];
      if(md(p,u,v)>=9)propose(v,u,-1,false);
    }
  }
  const size_t cap=min<size_t>(36,choices.size());
  partial_sort(choices.begin(),choices.begin()+cap,choices.end(),greater<>());
  for(size_t j=0;j<cap;++j){
    auto [wert,v,u,wall,separator]=choices[j];++met.trials;
    if(v==wall||u==wall)continue;
    auto a=route(v),b=route(u);
    if(wall>=0&&(find(a.begin(),a.end(),wall)!=a.end()||find(b.begin(),b.end(),wall)!=b.end()))continue;
    if(!attached(p,layout,a,spine[owner[v]],true))continue;
    if(!attached(p,layout,b,spine[owner[u]],true)){attached(p,layout,a,-1,false);continue;}
    ++met.pairs;
    return {move(a),move(b),owner[v],owner[u],wall,md(p,u,v),wert};
  }
  return {};
}
static void fill_board(const Problem& p,const vector<int>& spine,vector<char>& layout,int style,bool long_mode) {
  auto order=spine;
  if(style%2)reverse(order.begin(),order.end());
  if(style%4==2)rotate(order.begin(),order.begin()+order.size()/3,order.end());
  if(style%5==3)rotate(order.begin(),order.begin()+2*order.size()/3,order.end());
  if(style%5==4){mt19937 rot(543115+style);shuffle(order.begin(),order.end(),rot);}
  if(!long_mode){p.spurs(order,layout);return;}
  Setter w(p,move(layout));
  const int limit=(style%3==0?p.n+12:p.n/2+12);
  vector<int> subseq;
  auto fill=[&](const vector<int>& places,bool recurse){
    for(int v:places)if(v!=p.goal){
      vector<int> best;
      for(int u:p.adj[v]){
        auto a=w.chain(v,u,style,recurse?limit/2:limit);
        if(a.size()>best.size())best=move(a);
      }
      for(int u:best)w.saved[u]=1;
      if(!recurse)for(int j=2;j+1<int(best.size());j+=2)subseq.push_back(best[j]);
    }
  };
  fill(order,false);fill(subseq,true);
  layout=move(w.saved);
}
struct Entry{
  vector<char> cells;vector<int> scores;
  int style,kind,len,detour;double rank=0;
};
static vector<char> choose(Problem& p,const vector<int>& spine,const vector<char>& short_base,
                           Clock::time_point cutoff,Report& met,vector<vector<char>>* bank=nullptr,
                           const vector<vector<int>>* alternate=nullptr,
                           const vector<splice54::Family>* sp=nullptr,int cap=AHC054_WORK,int confirms=AHC054_TAPES) {
  const int z=p.n*p.n;

#ifndef AHC054_ANTITHETIC
#define AHC054_ANTITHETIC 0
#endif
  vector<vector<int>> order(AHC054_TAPES,vector<int>(z));
  mt19937 rng(54781319);
  for(int i=0;i<int(order.size());++i){
    auto&tape=order[i];
    if constexpr(AHC054_ANTITHETIC)if(i%2){tape=order[i-1];reverse(tape.begin(),tape.end());continue;}
    iota(tape.begin(),tape.end(),0);tape.erase(tape.begin()+p.start);shuffle(tape.begin(),tape.end(),rng);
  }
  vector<char> base(z);
  for(int v:spine)base[v]=1;
  Fictional sim(p);
  vector<Entry> all;
  auto eval=[&](Entry& e,int stop){
    while(int(e.scores.size())<stop){
      const int i=e.scores.size();
      int x=sim.evaluate(e.cells,order[i],cutoff);
      if(x<0)return false;
      e.scores.push_back(x);++met.simulations;
    }
    return true;
  };
  auto put=[&](vector<char> board,int style,int kind,int len,int detour,int pathlen=-1) {
    for(auto& e:all)if(e.cells==board)return false;
    if(!tree(p,board,pathlen<0?int(spine.size())-1:pathlen))abort();
    Entry e{move(board),{},style,kind,len,detour};
    if(!eval(e,3))return false;
    all.push_back(move(e));
    return true;
  };
  if(!put(short_base,-1,0,0,0))return short_base;
  // Reserve the previous frozen selected plan as the first common comparator,
  // not just the simple short-spur board.
  int tc=0,sc=0;
  const auto prior_cutoff=min(cutoff,Clock::now()+chrono::milliseconds(220));
  auto prev=static_portfolio(p,spine,short_base,prior_cutoff,tc,sc,true);
  met.simulations+=sc;
  put(move(prev),0,0,0,0);
  auto bounded_clock=cutoff-chrono::milliseconds(170);
  const int style_max=2*cap;
  vector<vector<int>> paths;
  vector<vector<char>> fingerprints;
  if(alternate){
    auto sorted=*alternate;
    stable_sort(sorted.begin(),sorted.end(),[](auto& u,auto& v){return u.size()>v.size();});
    fingerprints.push_back(base);
    for(auto& a:sorted){
      if(a.size()*100<spine.size()*75||paths.size()==7)break;
      vector<char> sig(z);
      for(int v:a)sig[v]=1;
      bool diverse=true;
      for(const auto& f:fingerprints){
        int diff=0;
        for(int v=0;v<z;++v)diff+=f[v]!=sig[v];
        if(diff*7<int(spine.size())){diverse=false;break;}
      }
      if(diverse){fingerprints.push_back(move(sig));paths.push_back(a);}
    }
  }
  int kinds_added=0,splice_used=0;
  for(int s=0;s<style_max&&Clock::now()<bounded_clock&&all.size()<size_t(cap);++s){
    auto board=base;
    int kind=0,total_pair=0,detour=0;
    if(sp&&!sp->empty()&&(AHC054_LAYER?all.size()>=28&&s%4!=3:s%4==2)&&splice_used<int(sp->size())){
      const auto& pick=(*sp)[splice_used++];
      fill(board.begin(),board.end(),0);
      for(int v:pick.q)board[v]=1;
      fill_board(p,pick.q,board,s+1,s%3!=0);
      if(put(move(board),s+1,7+pick.type,pick.q.size(),pick.d,int(pick.q.size())-1))++splice54::st.used;
      continue;
    }
    if(!paths.empty()&&s%2==1){
      const auto& other=paths[(s/2)%paths.size()];
      fill(board.begin(),board.end(),0);
      for(int v:other)board[v]=1;
      fill_board(p,other,board,s+1,s%3!=0);
      put(move(board),s+1,3,other.size(),0,int(other.size())-1);
      continue;
    }
    if(AHC054_VARIANT!=0 && s%4>=2){
      for(int iter=0;iter<1+(s%5>=3);++iter){
        auto pair=build_pair(p,spine,board,s+iter*11,AHC054_VARIANT!=2,met);
        if(pair.left.empty())continue;
        total_pair+=pair.left.size()+pair.right.size();
        detour=max(detour,abs(pair.anchor_l-pair.anchor_r)+int(pair.left.size()+pair.right.size())-pair.md);
      }
      // The no-pair fallback is counted as an ordinary candidate, not a folded board.
      if(total_pair>0)kind=AHC054_VARIANT;
    }
    fill_board(p,spine,board,s+1,s%3!=0);
    if(put(move(board),s+1,kind,total_pair,detour))kinds_added+=kind>0;
  }
  auto order_index=vector<int>(all.size());
  iota(order_index.begin(),order_index.end(),0);
  // Matched tapes; first eliminate the candidates using only early tapes.
  auto rank_by=[&](int count){
    for(int i:order_index){
      double sum=0.;
      for(int j=0;j<count;++j)sum+=all[i].scores[j];
      double val=sum/count;
      if constexpr(AHC054_RISK!=0){
        if(count>3){
          auto a=all[i].scores;
          sort(a.begin(),a.begin()+count);
          int k=max(1,count/5);
          double low=accumulate(a.begin(),a.begin()+k,0.0)/k;
          if(AHC054_RISK==1)val=0.89*val+0.11*low;
          if(AHC054_RISK==2)val=0.80*val+0.20*low;
        }
      }
      all[i].rank=val;
    }
    stable_sort(order_index.begin(),order_index.end(),[&](int u,int v){return all[u].rank>all[v].rank;});
  };
  rank_by(3);
  order_index.resize(min<size_t>(9,order_index.size()));
  auto ensure=[&](int x){if(x<int(all.size())&&find(order_index.begin(),order_index.end(),x)==order_index.end())order_index.push_back(x);};
  ensure(0);ensure(1);
  auto finish=[&](int m){
    vector<int> next;
    for(int i:order_index)if(eval(all[i],m))next.push_back(i);
    if(next.empty())return false;
    order_index=move(next);
    rank_by(m);
    return true;
  };
  int win=order_index.front();
  vector<int> all_fin=order_index;
  if(finish(8)){
    win=order_index.front();all_fin=order_index;
    if(Clock::now()+chrono::milliseconds(50)<cutoff){
      order_index.resize(min<size_t>(4,order_index.size()));
      if(finish(16)){win=order_index.front();if(confirms>16&&finish(confirms))win=order_index.front();}
    }
  }
  if constexpr(AHC054_SPLICE_CONFIRM>0){
    if(all[win].kind>=7){
      const int w=all[win].scores.size();
      int prior=-1;
      double value=-1;
      for(int k:all_fin)if(all[k].kind<7){
        auto &a=all[k];int n=min(w,int(a.scores.size()));
        const double r=accumulate(a.scores.begin(),a.scores.begin()+n,0.0)/n;
        if(r>value)value=r,prior=k;
      }
      if(prior>=0&&eval(all[prior],w)){
        double sum=0,ss=0;
        for(int i=0;i<w;++i){
          double d=all[win].scores[i]-all[prior].scores[i];sum+=d;ss+=d*d;
        }
        // Same artificial tape on both boards. Require some paired evidence
        // before evicting the best ordinary legal board.
        const double mean=sum/w;
        const double sd=w>1?sqrt(max(0.0,(ss-w*mean*mean)/(w-1))):0;
        constexpr double gamma=AHC054_SPLICE_CONFIRM==1?0.36:0.65;
        if(mean<gamma*sd/sqrt(double(w)))win=prior;
      }
    }
  }
  const auto& e=all[win];
  met.selected=e.kind;met.length=e.len;met.detour=e.detour;
  splice54::st.chosen=e.kind;splice54::st.score=int(e.rank);
  if(bank){
    bank->clear();bank->push_back(e.cells);
    for(int i:all_fin)if(i!=win)bank->push_back(all[i].cells);
  }
  return e.cells;
}
}

#ifndef AHC054_MULTI
#define AHC054_MULTI 1
#endif
#ifndef AHC054_SWITCH
#define AHC054_SWITCH 0
#endif
#ifndef AHC054_PLAN_MS
#define AHC054_PLAN_MS 1050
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
#ifndef AHC054_MATURE
#define AHC054_MATURE 1
#endif
#ifndef AHC054_MATURE_MS
#define AHC054_MATURE_MS 140
#endif
namespace mature54{
struct Mark{int value=0,u=-1,type=0;vector<int> edit;};
using MarkSet=vector<Mark>;
int suffix(Fictional& sim,const vector<char>& cells,const vector<int>& tape,const Fictional::MotionTrace&t,
           const vector<int>& changes,int before,Clock::time_point end) {
    int s=INT_MAX;
    for(int v:changes)s=min(s,t.seen_at[sim.pad[v]]);
    if(s==INT_MAX)return before;
    ++splice54::st.early;splice54::st.late+=s;
    vector<char> known(cells.size());
    for(int i=0;i<int(cells.size());++i)if(t.seen_at[sim.pad[i]]<s)known[i]=1+!cells[i];
    const auto unpad=[&](int v){return v<0?-1:(v/sim.w-1)*sim.p.n+(v%sim.w-1);};
    auto rem=sim.evaluate(cells,tape,end,&known,unpad(t.position[s]),unpad(t.target[s]),nullptr,-1,true,nullptr,t.cursor[s]);
    return rem<0?rem:s+rem;
}
vector<char> improve(const Problem& p,const vector<char>& base,Clock::time_point end,bool prefix=true){
    if(Clock::now()+chrono::milliseconds(18)>=end)return base;
    const int n=p.n*p.n;
    vector<int> ord(n,-1),par(n,-1),root(n,-1),depth(n),vis(n,-1),q{p.goal};
    ord[p.goal]=0;par[p.goal]=p.goal;
    for(int k=0;k<int(q.size());++k){
        int v=q[k];for(int u:p.adj[v])if(base[u]&&ord[u]<0)ord[u]=ord[v]+1,par[u]=v,q.push_back(u);
    }
    vector<int> spine{p.start};
    while(spine.back()!=p.goal)spine.push_back(par[spine.back()]);
    for(int i=0;i<int(spine.size());++i)root[spine[i]]=i;
    for(int v:q)if(root[v]<0){root[v]=root[par[v]];depth[v]=depth[par[v]]+1;}
    for(int v:spine)if(v!=p.goal&&v!=p.start){
        for(int u:p.adj[v])if(base[u]&&depth[u]==1)
            for(int a:p.adj[u])if(depth[a]>=2)vis[a]=v;
    }
    constexpr int T=9;
    vector<vector<int>> orders(T,vector<int>(n));vector<Fictional::MotionTrace> tr(T);vector<int> steps(T,-1);
    mt19937 rng(1439818);
    for(auto& a:orders){iota(a.begin(),a.end(),0);a.erase(a.begin()+p.start);shuffle(a.begin(),a.end(),rng);}
    Fictional sim(p);
    auto prepare=[&](int upto){
        int at=0;for(;at<upto&&Clock::now()+chrono::milliseconds(3)<end;++at)if(steps[at]<0){
            steps[at]=sim.evaluate(base,orders[at],end,nullptr,-1,-1,nullptr,-1,true,&tr[at]);
            if(steps[at]<0)break;
        }
        return at==upto;
    };
    if(!prepare(3))return base;
    vector<vector<int>> children(n);for(int v:q)if(v!=p.goal)children[par[v]].push_back(v);
    MarkSet list;
    auto add=[&](vector<int> edit,int u,int ra,int type){
        int act=0,birth=0;
        for(int i=0;i<3;++i){
            int s=INT_MAX;
            for(int a:edit)s=min(s,tr[i].seen_at[sim.pad[a]]);
            if(s<steps[i]-2){
                const int at=(tr[i].position[s]/sim.w-1)*p.n+(tr[i].position[s]%sim.w-1);
                birth+=min(s,300)/8+abs(root[at]-root[ra]);
                ++act;
            }
        }
        if(!act)return;
        int opposite=0;
        for(int a:edit)for(int v:p.adj[a])for(int b:p.adj[v])if(root[b]>=0)
            opposite=max(opposite,abs(root[b]-root[ra]));
        int val=2*opposite+16*act+birth+int(edit.size())*3+int(rng()%31);
        list.push_back({val,u,type,move(edit)});
    };
    for(int v:q)if(depth[v]>=1&&v!=p.start&&v!=p.goal){
        if(depth[v]>=2||root[v]>int(spine.size())/4){
            vector<int> cut{v};for(int i=0;i<int(cut.size())&&cut.size()<35;++i)
                for(int w:children[cut[i]])if(depth[w]>depth[cut[i]])cut.push_back(w);
            if(cut.size()<=14)add(move(cut),v,v,0);
        }
    }
    vector<char> mutable_board=base;
    for(int u=0;u<n;++u)if(p.empty[u]&&!base[u]){
        int ptr=-1,degree=0;
        for(int v:p.adj[u])if(base[v])++degree,ptr=v;
        if(degree!=1||ptr==p.goal)continue;
        vector<int> tip{u};mutable_board[u]=1;
        if((u+ptr)%4!=0)for(int k=0;k<2;++k){
            int best=-1,key=-1,tail=tip.back();
            for(int v:p.adj[tail])if(p.empty[v]&&!mutable_board[v]){
                int count=0,opp=0;
                for(int a:p.adj[v]){
                    count+=mutable_board[a];
                    if(!base[a])for(int b:p.adj[a])if(root[b]>=0)opp=max(opp,abs(root[ptr]-root[b]));
                }
                if(count!=1)continue;
                if(opp>key)key=opp,best=v;
            }
            if(best<0)break;
            tip.push_back(best);mutable_board[best]=1;
        }
        add(tip,u,ptr,1);
        for(int v:tip)mutable_board[v]=0;
    }
    stable_sort(list.begin(),list.end(),[](auto&a,auto&b){return a.value>b.value;});
    auto trial=base;
    struct Race{Mark z;vector<int> scores;};
    vector<Race> selected;
    auto eval=[&](Race& r,int k){
        for(int u:r.z.edit)trial[u]=!base[u];
        for(int i=r.scores.size();i<k;++i){
            int n=prefix?suffix(sim,trial,orders[i],tr[i],r.z.edit,steps[i],end)
                 :sim.evaluate(trial,orders[i],end);
            if(n<0)break;
            r.scores.push_back(n-steps[i]);
        }
        for(int u:r.z.edit)trial[u]=base[u];
        return int(r.scores.size())==k;
    };
    auto score=[](const Race& r){return accumulate(r.scores.begin(),r.scores.end(),0);};
    for(int i=0;i<min(18,int(list.size()))&&Clock::now()+chrono::milliseconds(4)<end;++i){
        Race r{move(list[i]),{}};
        if(!eval(r,3))break;
        ++splice54::st.stand;
        if(score(r)>0)selected.push_back(move(r));
    }
    if(selected.empty()||!prepare(T))return base;
    stable_sort(selected.begin(),selected.end(),[&](auto&a,auto&b){return score(a)>score(b);});
    if(selected.size()>5)selected.resize(5);
    int best=0;vector<int> edit;
    for(auto& r:selected)if(eval(r,T)){
        int x=score(r);
        if(x>best){best=x;edit=r.z.edit;}
    }
    for(int u:edit)trial[u]=!base[u];
    if(!edit.empty()){
        assert(fold54::tree(p,trial,int(spine.size())-1));
        splice54::st.score=best/T;splice54::st.chosen=9;
    }
    return trial;
}
}

#ifndef AHC054_GUARD
#define AHC054_GUARD 1
#endif
#ifndef AHC054_GUARD_LIMIT
#define AHC054_GUARD_LIMIT 32
#endif
namespace guard54{
struct Stats{int checks=0,losses=0,fallback=0,ratio=0,deadline=0,prior_eq=0;};
Stats st;
vector<char> elect(const Problem& p,const vector<char>& base,const vector<char>& candidate,Clock::time_point end) {
    if(base==candidate){st.prior_eq=1;return base;}
    constexpr int R=AHC054_GUARD_LIMIT;
    vector<int> order(p.n*p.n);iota(order.begin(),order.end(),0);order.erase(order.begin()+p.start);
    mt19937 rng(527142591);
    Fictional replay(p);
    double reference=0,delta=0,sq=0;
    vector<double> rel;
    for(int k=0;k<R;++k){
        shuffle(order.begin(),order.end(),rng);
        if(Clock::now()+chrono::milliseconds(3)>=end){++st.deadline;break;}
        int a=replay.evaluate(base,order,end),b=replay.evaluate(candidate,order,end);
        if(a<=0||b<=0){++st.deadline;break;}
        reference+=a;
        const double d=b-a;delta+=d;sq+=d*d;rel.push_back(double(b)/a);
        st.losses+=a-b>max(280.0,(AHC054_GUARD==1?.47:.42)*a);
        ++st.checks;
        if(st.losses>(AHC054_GUARD==1?3:1)){st.fallback=1;return base;}
    }
    const int n=rel.size();
    if(n<16){st.fallback=2;return base;}
    sort(rel.begin(),rel.end());
    const double m=delta/n,err=sqrt(max(0.,(sq-n*m*m)/(n-1))/n);
    st.ratio=lround(1000*rel[n/2]);
    const double required=max(reference/n*(AHC054_GUARD==1?.025:.045),err*(AHC054_GUARD==1?.20:.45));
    if(m<required){st.fallback=3;return base;}
    return candidate;
}
}

#ifndef AHC054_MULTI_GUARD
#define AHC054_MULTI_GUARD 2
#endif
#ifndef AHC054_GUARD_MS
#define AHC054_GUARD_MS 170
#endif
namespace multiguard54{
struct Trial{
    vector<char> q;int samples=0,shocks=0;double x=0,y=0,ss=0,score=0;
    int kind;
};
struct Stats {int entrants=0,shocks=0,base=0,test=0,finish=0;};
Stats count;
vector<char> elect(const Problem& p,const vector<char>& fallback,const vector<char>& best,
                const vector<vector<char>>& bank,Clock::time_point end){
    vector<Trial> cand;
    const int K=AHC054_MULTI_GUARD==3?5:4;
    auto add=[&](const vector<char>& b,int kind){
        if(b==fallback)return;
        for(auto& a:cand)if(a.q==b)return;
        cand.push_back({b,0,0,0,0,0,0,kind});
    };
    add(best,1);
    // Use both the untouched shortlist winner and structurally different
    // backup layouts rather than four near-identical cuts of the same tree.
    if(!bank.empty())add(bank.front(),2);
    for(int j=1;j<int(bank.size())&&int(cand.size())<K;++j){
        bool different=true;
        for(auto& a:cand){
            int count=0;for(int k=0;k<int(a.q.size());++k)count+=a.q[k]!=bank[j][k];
            if(count<int(a.q.size()/28)){different=false;break;}
        }
        if(different)add(bank[j],3);
    }
    for(int j=1;j<int(bank.size())&&int(cand.size())<K;++j)add(bank[j],3);
    count.entrants=cand.size();
    if(cand.empty())return fallback;
    constexpr int M=32;
    const int n=p.n*p.n;
    vector<vector<int>> tape(M,vector<int>(n));
    vector<int> ref(M,-1);
    mt19937 rng(527142591);
    for(auto& g:tape){iota(g.begin(),g.end(),0);g.erase(g.begin()+p.start);shuffle(g.begin(),g.end(),rng);}
    Fictional sim(p);
    vector<int> alive(cand.size());iota(alive.begin(),alive.end(),0);
    int acceptable=-1,best_round=0;
    for(int stage:{8,16,24,32}){
        if(Clock::now()+chrono::milliseconds(5)>=end)break;
        vector<int> next;
        for(int j:alive){
            auto &c=cand[j];
            bool finish=true;
            for(int i=c.samples;i<stage;++i){
                if(Clock::now()+chrono::milliseconds(2)>=end){finish=false;break;}
                if(ref[i]<0)ref[i]=sim.evaluate(fallback,tape[i],end);
                int s=sim.evaluate(c.q,tape[i],end);
                if(ref[i]<=0||s<=0){finish=false;break;}
                const int r=ref[i],d=s-r;
                c.samples++;c.x+=r;c.y+=s;c.ss+=double(d)*d;++count.test;
                if(r-s>max(280.,.47*r)){++c.shocks;++count.shocks;}
                if(c.shocks>3||(c.samples>=10&&c.samples<=16&&c.shocks>=3&&AHC054_MULTI_GUARD!=2)){finish=false;break;}
            }
            if(!finish)continue;
            const int z=c.samples;
            const double m=(c.y-c.x)/z,sd=z>1?sqrt(max(0.0,(c.ss-z*m*m)/(z-1))):0;
            c.score=m-0.20*sd/sqrt(z)-0.015*c.x/z;
            const double required=max((AHC054_MULTI_GUARD==2?.025:.035)*c.x/z,sd/sqrt(z)*.22);
            if(z>=16&&m>=required&&c.shocks<=max(1,z/10)){
                if(best_round<z||acceptable<0||c.score>cand[acceptable].score)acceptable=j,best_round=z;
            }
            if(m>=-0.08*c.x/z || (stage==8&&int(next.size())<2))next.push_back(j);
        }
        if(next.empty())break;
        stable_sort(next.begin(),next.end(),[&](int a,int b){return cand[a].score>cand[b].score;});
        if(stage>=16&&next.size()>2)next.resize(2);
        else if(stage==8&&next.size()>3)next.resize(3);
        alive.swap(next);
    }
    acceptable=-1;double top=-1e30;
    for(int i=0;i<int(cand.size());++i){
        const auto &c=cand[i];const int z=c.samples;
        if(z<16||c.shocks>max(1,z/10))continue;
        const double m=(c.y-c.x)/z,sd=sqrt(max(0.0,(c.ss-z*m*m)/(z-1)));
        const double required=max((AHC054_MULTI_GUARD==2?.025:.035)*c.x/z,sd/sqrt(z)*.22);
        const double score=m-0.20*sd/sqrt(z)-0.015*c.x/z;
        if(m>=required&&score>top){top=score;acceptable=i;best_round=z;}
    }
    if(acceptable<0){guard54::st.fallback=1;++count.base;return fallback;}
    ++count.finish;
    guard54::st.checks=best_round;guard54::st.losses=cand[acceptable].shocks;
    splice54::st.chosen=13+cand[acceptable].kind;
    return cand[acceptable].q;
}
}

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
  vector<vector<int>> alternate;
  const int construction_ms=AHC054_EPOCHS>=38?360:280;
  const auto spine=flat_trail(p,begin+chrono::milliseconds(construction_ms),AHC054_EPOCHS,AHC054_MULTI?&alternate:nullptr);
  vector<char> base(p.n*p.n);
  for(int v:spine)base[v]=1;
  p.spurs(spine,base);
  fold54::Report meta;
  const auto plan_end=begin+chrono::milliseconds(AHC054_PLAN_MS);
  const auto active_end=begin+chrono::milliseconds(AHC054_ACTIVE_MS);
  vector<vector<char>> bank;
  vector<char> escrow;
  if constexpr(AHC054_GUARD>0){
    fold54::Report previous;
    escrow=fold54::choose(p,spine,base,min(plan_end-chrono::milliseconds(410),Clock::now()+chrono::milliseconds(375)),
       previous,nullptr,AHC054_MULTI?&alternate:nullptr,nullptr,28,16);
  }
  const auto candid_end=plan_end-chrono::milliseconds(AHC054_GUARD?(AHC054_MULTI_GUARD?AHC054_GUARD_MS:145):0);
  vector<splice54::Family> sp;
  const auto split_end=min(candid_end-chrono::milliseconds(220),Clock::now()+chrono::milliseconds(AHC054_TIME_SPLICE));
  if constexpr(AHC054_SPLICE==1||AHC054_SPLICE>=3)
      sp=splice54::combine(p,spine,alternate,split_end);
  if constexpr(AHC054_SPLICE>=2){
      auto r=residual54::find_paths(p,spine,alternate,split_end);
      if constexpr(AHC054_SPLICE==2)sp=move(r);
      else {
          vector<splice54::Family> alt;
          for(int i=0;i<int(max(sp.size(),r.size()));++i){
              if(i<int(sp.size()))alt.push_back(move(sp[i]));
              if(i<int(r.size()))alt.push_back(move(r[i]));
          }
          sp=move(alt);
      }
  }
  auto static_board=fold54::choose(p,spine,base,candid_end-chrono::milliseconds(AHC054_MATURE?AHC054_MATURE_MS:0),meta,&bank,AHC054_MULTI?&alternate:nullptr,&sp);
  if constexpr(AHC054_MATURE>0)
     if(!bank.empty()){
       static_board=mature54::improve(p,static_board,candid_end,AHC054_MATURE==1);
       bank.front()=static_board;
     }
  if constexpr(AHC054_GUARD>0){
       if constexpr(AHC054_MULTI_GUARD)static_board=multiguard54::elect(p,escrow,static_board,bank,plan_end);
       else static_board=guard54::elect(p,escrow,static_board,plan_end);
       if(!bank.empty())bank.front()=static_board;
       if(guard54::st.fallback){splice54::st.chosen=10+guard54::st.fallback;}
  }
  if(bank.empty())bank.push_back(static_board);
  assert(bank.front()==static_board);
  if constexpr(AHC054_SPLICE_STATS){
    const auto q=splice54::st;
    cerr<<"Z "<<q.spans<<' '<<q.valid<<' '<<q.created<<' '<<q.extra<<' '<<q.used<<' '
       <<q.chosen<<' '<<q.score<<' '<<q.early<<' '<<q.late<<' '<<q.stand<<'\n';
  }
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

static int act(Clock::time_point begin) {
  ios::sync_with_stdio(false);cin.tie(nullptr);
  Problem p;p.read();
  // Common frozen prior: exactly the same deterministic 30 starts as before.
  auto spine=flat_trail(p,begin+chrono::milliseconds(300));
  vector<char> base(p.n*p.n);
  for(int v:spine)base[v]=1;
  if(AHC054_MODE!=3&&AHC054_MODE!=4)p.spurs(spine,base);
  const auto deadline=begin+chrono::milliseconds(AHC054_PORT_MS);
  const bool uniform=AHC054_MODE==1||AHC054_MODE==4;
  const bool policy=AHC054_MODE>=1&&AHC054_MODE<=4;
  Setter w(p,base);
  Posterior belief(p);
  fold54::Report report;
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
      w.saved=fold54::choose(p,spine,base,deadline,report);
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
    cerr<<"P "<<report.possible<<' '<<report.near<<' '<<report.pairs<<' '<<report.trials<<' '<<report.simulations<<' '<<report.selected<<' '<<report.length<<' '<<report.detour<<'\n';
    const double ms=chrono::duration<double,milli>(Clock::now()-begin).count();
    cerr<<"S "<<spine.size()-1<<' '<<steps<<' '<<opened<<' '<<chains<<' '<<trials<<' '
        <<informative<<' '<<belief.zero<<' '<<mismatch<<' '<<sum_prob<<' '<<sum_uniform<<' '
        <<port<<' '<<simulated<<' '<<ms<<'\n';
  }
  return 0;
}
}
int main(){return online54::act(Clock::now());}
