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
struct Fictional {
  static constexpr int CAP=42*42;
  const Problem& p;
  int w,area,start,goal;
  int16_t dist[CAP],q[CAP],blocked[CAP],pad[CAP];
  char known[CAP],open[CAP];
  array<int,4> delta;
  explicit Fictional(const Problem& p):p(p),w(p.n+2),area(w*w),delta{-w,w,-1,1} {
    for(int u=0;u<p.n*p.n;++u)pad[u]=(u/p.n+1)*w+(u%p.n+1);
    start=pad[p.start];goal=pad[p.goal];
  }
  void from(int dest) {
    memcpy(dist,blocked,area*sizeof(dist[0]));
    dist[dest]=0;q[0]=dest;
    int tail=1;
    for(int i=0;i<tail;++i) {
      int v=q[i],d=dist[v]+1;
#define AHC054_FIC(z) if(dist[z]==-1){dist[z]=d;q[tail++]=z;}
      AHC054_FIC(v-w) AHC054_FIC(v+w) AHC054_FIC(v-1) AHC054_FIC(v+1)
#undef AHC054_FIC
    }
  }
  struct Checkpoint {int turn=-1,pos=-1,goal=-1,ptr=-1; vector<char> public_cells;};
  int evaluate(const vector<char>& cells,const vector<int>& order,Clock::time_point deadline,
               const vector<char>* initial=nullptr,int initial_pos=-1,int initial_target=-1,
               Checkpoint* snapshot=nullptr,int at_step=-1) {
    fill_n(known,area,3);fill_n(blocked,area,-2);fill_n(open,area,0);
    for(int i=0;i<p.n*p.n;++i){known[pad[i]]=0;blocked[pad[i]]=-1;open[pad[i]]=cells[i];}
    known[start]=1;
    int pos=start,target=-1,at=0;
    if(initial){
      pos=pad[initial_pos];target=initial_target>=0?pad[initial_target]:-1;
      for(int i=0;i<p.n*p.n;++i){
        known[pad[i]]=(*initial)[i];
        if((*initial)[i]==2)blocked[pad[i]]=-2;
        if((*initial)[i])assert(cells[i]==((*initial)[i]==1));
      }
      if(target>=0)from(target);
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
      for(int dv:delta)for(int u=pos+dv;known[u]!=3;u+=dv) {
        if(open[u])known[u]=1;
        else {if(known[u]!=2){changed=true;known[u]=2;blocked[u]=-2;}break;}
      }
      if(known[goal]){
        if(changed||target!=goal){target=goal;from(target);}
      } else {
        if(changed&&target>=0)from(target);
        if(target<0||known[target]||dist[pos]<0) {
          from(pos);
          while(at<int(order.size())&&(known[pad[order[at]]]||dist[pad[order[at]]]<0))++at;
          if(at==int(order.size()))return -2;
          target=pad[order[at++]];from(target);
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
#define AHC054_WORK 28
#endif
// Research variants: 0 expanded identical-shape portfolio,
// 1 residual paired branches, 2 matched far-tip branches, 3 dynamic suffix (separate).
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
                           const vector<vector<int>>* alternate=nullptr) {
  const int z=p.n*p.n;
  vector<vector<int>> order(16,vector<int>(z));
  mt19937 rng(54781319);
  for(auto& tape:order){iota(tape.begin(),tape.end(),0);tape.erase(tape.begin()+p.start);shuffle(tape.begin(),tape.end(),rng);}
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
  const int style_max=2*AHC054_WORK;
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
  int kinds_added=0;
  for(int s=0;s<style_max&&Clock::now()<bounded_clock&&all.size()<size_t(AHC054_WORK);++s){
    auto board=base;
    int kind=0,total_pair=0,detour=0;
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
      all[i].rank=sum/count;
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
      if(finish(16))win=order_index.front();
    }
  }
  const auto& e=all[win];
  met.selected=e.kind;met.length=e.len;met.detour=e.detour;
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
  vector<vector<int>> alternate;
  const auto spine=flat_trail(p,begin+chrono::milliseconds(280),30,AHC054_MULTI?&alternate:nullptr);
  vector<char> base(p.n*p.n);
  for(int v:spine)base[v]=1;
  p.spurs(spine,base);
  fold54::Report meta;
  const auto plan_end=begin+chrono::milliseconds(AHC054_PLAN_MS);
  const auto active_end=begin+chrono::milliseconds(AHC054_ACTIVE_MS);
  vector<vector<char>> bank;
  const auto static_board=fold54::choose(p,spine,base,plan_end,meta,&bank,AHC054_MULTI?&alternate:nullptr);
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
#define AHC054_FAST_REPLAY 1
#define AHC054_REPLAY_STATS 1
struct FastFictional {
  static constexpr int CAP=42*42;
  const Problem& p;
  int w,area,start,goal;
  int16_t dist[CAP],q[CAP],blocked[CAP],pad[CAP];
  char known[CAP],open[CAP],ray_done[CAP];
  long long visits=0,ray_visits=0;
  array<int,4> delta;
  explicit FastFictional(const Problem& p):p(p),w(p.n+2),area(w*w),delta{-w,w,-1,1} {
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
// A deletion-only provisional map cannot improve any competing path.
// Keep the canonical shortest suffix until a new wall lies on it.
struct RouteFictional {
    using MotionTrace=FastFictional::MotionTrace;
    static constexpr int CAP=42*42;
    const Problem& p;
    int w,area,start,goal;
    array<int,4> delta;
    int16_t dist[CAP],blocked[CAP],fifo[CAP],pad[CAP],seq[CAP],offset[CAP];
    int stamp[CAP],time=0,head=0,len=0;
    char known[CAP],open[CAP],rays[CAP];
    long long visits=0,ray_visits=0,path_reused=0,path_hit=0,rebuilds=0,revealed_walls=0;
    explicit RouteFictional(const Problem& p):p(p),w(p.n+2),area(w*w),delta{-w,w,-1,1}{
        for(int i=0;i<p.n*p.n;++i)pad[i]=(i/p.n+1)*w+(i%p.n+1);
        start=pad[p.start];goal=pad[p.goal];
    }
    void flood(int v,int stop=-1){
        memcpy(dist,blocked,area*sizeof(dist[0]));
        int t=1;fifo[0]=v;dist[v]=0;
        for(int i=0;i<t;++i){
            int at=fifo[i],d=dist[at]+1;
            if(at==stop)break;
            ++visits;
#define AHC054_ROUTE_DIR(q) if(dist[q]==-1){dist[q]=d;fifo[t++]=q;}
            AHC054_ROUTE_DIR(at-w) AHC054_ROUTE_DIR(at+w) AHC054_ROUTE_DIR(at-1) AHC054_ROUTE_DIR(at+1)
#undef AHC054_ROUTE_DIR
        }
    }
    bool rebuild(int pos,int target){
        ++rebuilds;
        flood(target,pos);
        head=0;len=0;++time;
        if(dist[pos]<0)return false;
        assert(pos!=target);
        while(pos!=target){
            int chosen=-1;
            int here=dist[pos];
            for(int dv:delta)if(dist[pos+dv]==here-1){chosen=pos+dv;break;}
            if(chosen<0)abort();
            stamp[chosen]=time;offset[chosen]=len;seq[len++]=chosen;pos=chosen;
        }
        return true;
    }
    int evaluate(const vector<char>& cells,const vector<int>& order,Clock::time_point deadline,
        const vector<char>* initial=nullptr,int initial_pos=-1,int initial_target=-1,
        FastFictional::Checkpoint* unused=nullptr,int at_step=-1,bool fast=true,
        MotionTrace* trace=nullptr,int cursor=0){
        assert(!unused && at_step<0 && fast);
        fill_n(known,area,3);fill_n(blocked,area,-2);fill_n(open,area,0);
        fill_n(rays,area,0);fill_n(stamp,area,0);
        time=0;head=0;len=0;
        for(int i=0;i<p.n*p.n;++i){known[pad[i]]=0;blocked[pad[i]]=-1;open[pad[i]]=cells[i];}
        known[start]=1;
        int pos=start,target=-1,at=cursor;
        if(trace){trace->seen_at.assign(area,INT_MAX);trace->seen_at[start]=-1;}
        if(initial){
            pos=pad[initial_pos];target=initial_target>=0?pad[initial_target]:-1;
            for(int i=0;i<p.n*p.n;++i){
                known[pad[i]]=(*initial)[i];
                if((*initial)[i]==2)blocked[pad[i]]=-2;
                if((*initial)[i])assert(cells[i]==((*initial)[i]==1));
            }
            if(target>=0&&!known[target]){if(!rebuild(pos,target))target=-1;}
        }
        for(int step=0;step<60000;++step){
            if(pos==goal)return step;
            if(step%64==0&&Clock::now()>=deadline)return -1;
            if(trace){trace->position.push_back(pos);trace->target.push_back(target);trace->cursor.push_back(at);}
            const int previous_target=target;
            bool hit=false,changed=false;
            if(!rays[pos]){
                rays[pos]=1;
                for(int dv:delta)for(int u=pos+dv;known[u]!=3;u+=dv){
                    ++ray_visits;
                    if(trace&&trace->seen_at[u]==INT_MAX)trace->seen_at[u]=step;
                    if(open[u])known[u]=1;
                    else{
                        if(known[u]!=2){
                            ++revealed_walls;changed=true;
                            known[u]=2;blocked[u]=-2;
                            if(len>head&&stamp[u]==time&&offset[u]>=head)hit=true;
                        }
                        break;
                    }
                }
            }
            if(hit)++path_hit;
            bool reused=false;
            if(known[goal]){
                if(target!=goal||hit||head>=len){
                    target=goal;
                    if(!rebuild(pos,target))return -2;
                } else reused=true;
            }else{
                if(target>=0&&!known[target]&&hit){
                    if(!rebuild(pos,target))target=-1;
                } else if(target>=0&&!known[target]&&head<len)reused=true;
                if(target<0||known[target]||head>=len){
                    flood(pos);
                    while(at<int(order.size())&&(known[pad[order[at]]]||dist[pad[order[at]]]<0))++at;
                    if(at==int(order.size()))return -2;
                    target=pad[order[at++]];
                    if(!rebuild(pos,target))return -2;
                }
            }
            if(reused&&changed&&previous_target==target)++path_reused;
            if(head>=len||!open[seq[head]])return -2;
            pos=seq[head++];
        }
        return -1;
    }
};
#ifndef AHC054_DEADLINE_MS
#define AHC054_DEADLINE_MS 1260
#endif
#ifndef AHC054_ADD45
#define AHC054_ADD45 0
#endif
#ifndef AHC054_TAIL_TAPES
#define AHC054_TAIL_TAPES 20
#endif
#ifndef AHC054_ROUTE_CACHE
#define AHC054_ROUTE_CACHE 1
#endif
#ifndef AHC054_MAX_POOL
#define AHC054_MAX_POOL 54
#endif
namespace confirmed54 {
using Sim=conditional_t<AHC054_ROUTE_CACHE!=0,RouteFictional,FastFictional>;
struct Data{
    int early=0,finish=0,seeded=0,extra=0,pool=0,abs=0,selected=0,earlypool=0,finalpool=0,lower=0,shorter=0;
    long long expansions=0,rays=0;
};
struct Candidate{vector<char> a;vector<int> v;int sum=0,len=0,tag=0;};
static vector<char> pick(Problem& p,Clock::time_point origin,Data& m,vector<char>* old_out,
    vector<vector<int>>* original_out,vector<vector<int>>* novel_out){
    const int Z=p.n*p.n;
    const auto stop=origin+chrono::milliseconds(AHC054_DEADLINE_MS);
    const auto core_end=min(origin+chrono::milliseconds(760),stop-chrono::milliseconds(245));
    vector<vector<int>> trails,bonus;auto path=flat_trail(p,min(core_end-chrono::milliseconds(105),origin+chrono::milliseconds(280)),30,&trails);
    vector<char> initial(Z);
    for(int v:path)initial[v]=1;
    p.spurs(path,initial);
    fold54::Report rep;
    vector<vector<char>> spare;
    auto old=fold54::choose(p,path,initial,core_end,rep,&spare,&trails);
    m.early=rep.simulations;m.seeded=trails.size();
    *old_out=old;
    if(Clock::now()+chrono::milliseconds(120)>=stop)return old;
    // The causal shadow performs the same extra construction, but does not
    // let those geometries compete. Both arms can add the same number of boards.
    (void)flat_trail(p,min(stop-chrono::milliseconds(110),Clock::now()+chrono::milliseconds(130)),45,&bonus);
    m.extra=bonus.size();
    *original_out=trails;
    *novel_out=bonus;
    vector<pair<vector<int>,int>> geo;
    for(auto& x:trails)geo.emplace_back(move(x),1);
    if(AHC054_ADD45)for(auto& x:bonus)geo.emplace_back(move(x),2);
    stable_sort(geo.begin(),geo.end(),[](const auto& a,const auto& b){return a.first.size()>b.first.size();});
    vector<Candidate> bank;
    MaskedBfsWorkspace w(Z);
    auto put=[&](vector<char> a,int d,int tag){
        if(any_of(bank.begin(),bank.end(),[&](const Candidate& x){return x.a==a;}))return;
        if(d<0){w.run(p.adj,p.start,[&](int u){return a[u];});d=w.distance(p.goal);}
        assert(fold54::tree(p,a,d));
        bank.push_back({move(a),{},0,d,tag});
    };
    put(old,-1,0);
    vector<vector<int>> q(AHC054_TAIL_TAPES,vector<int>(Z));
    mt19937 g(3516291171);
    for(auto& t:q){iota(t.begin(),t.end(),0);t.erase(t.begin()+p.start);shuffle(t.begin(),t.end(),g);}
    const auto cut=min(stop-chrono::milliseconds(100),Clock::now()+chrono::milliseconds(80));
    for(int i=0;i<108&&bank.size()<AHC054_MAX_POOL&&Clock::now()<cut&&!geo.empty();++i){
        const auto& [route,tag]=geo[(i<37?i:5*i)%geo.size()];
        if(route.size()*100<path.size()*72&&i<37)continue;
        vector<char> a(Z);
        for(int v:route)a[v]=1;
        fold54::fill_board(p,route,a,i+41,i%3!=0);
        put(move(a),int(route.size())-1,tag);
    }
    m.earlypool=bank.size()-1;
    Sim sim(p);
    auto eval=[&](int i,int cap,Clock::time_point until){
        auto& a=bank[i];
        while(int(a.v.size())<cap){
            int v=sim.evaluate(a.a,q[a.v.size()],until);
            if(v<0)return false;
            a.v.push_back(v);++m.finish;
        }
        a.sum=accumulate(a.v.begin(),a.v.begin()+cap,0);return true;
    };
    vector<int> ids(bank.size());iota(ids.begin(),ids.end(),0);
    for(auto [cap,len,hold]:array<array<int,3>,3>{{{4,12,190},{9,5,115},{AHC054_TAIL_TAPES,4,0}}}){
        auto until=stop-chrono::milliseconds(hold);
        if(Clock::now()>=until)break;
        vector<int> live;
        // Always score the actual comparator before any optional finalist.
        if(!eval(0,cap,until))break;
        live.push_back(0);
        for(int i:ids)if(i!=0 && eval(i,cap,until))live.push_back(i);
        stable_sort(live.begin(),live.end(),[&](int a,int b){return bank[a].sum>bank[b].sum;});
        if(cap!=AHC054_TAIL_TAPES){
            if(int(live.size())>len)live.resize(len);
            ids=move(live);continue;
        }
        m.finalpool=int(live.size())-1;
        int pick=0;
        const auto& base=bank[0];
        for(int i:live)if(i){
            const auto& a=bank[i];
            int bad=0,min_group[2]{};
            for(int t=0;t<cap;++t){
                int y=a.v[t]-base.v[t];
                bad+=y<=-270&&-y*100>base.v[t]*40;
                min_group[t>=cap/2]+=y;
            }
            if(bad<=1&&a.sum>=base.sum+cap*8 && min_group[0]>=-cap*3 && min_group[1]>=-cap*3){
                pick=i;break;
            }
        }
        m.selected=bank[pick].tag;
        m.abs=bank[pick].sum;
        m.lower=bank[pick].sum-base.sum;
        m.shorter=bank[pick].len-base.len;
        m.expansions=sim.visits;m.rays=sim.ray_visits;
        if(pick)return move(bank[pick].a);
    }
    m.expansions=sim.visits;m.rays=sim.ray_visits;
    return old;
}
}
namespace dual54{
struct Result {
    int dose=0,min_pair=INT_MAX,q25=INT_MIN,wins=0,catastrophic=0,lower_sum=0;
};
struct E {
    vector<char> board;
    vector<int> values;
    int phys=0,type=0;
    double average=0;
};
struct Study {
    Problem& p;
    int z;
    vector<char> prior,shadow;
    vector<vector<int>> tapes;
    vector<int> y,zeta;
    RouteFictional fict;
    int full_eval=0;
    explicit Study(Problem& p,vector<char> prior,vector<char> shadow):
      p(p),z(p.n*p.n),prior(move(prior)),shadow(move(shadow)),fict(p){}
    bool prepare(bool strata,Clock::time_point end){
        vector<vector<int>> all(36,vector<int>(z));vector<int> first,second,per(36),rx(36),ry(36);
        mt19937 rng(1428213399);
        bool eql=prior==shadow;
        for(auto& tape:all){
            iota(tape.begin(),tape.end(),0);
            tape.erase(tape.begin()+p.start);
            shuffle(tape.begin(),tape.end(),rng);
            int a=fict.evaluate(prior,tape,end),b=eql?a:fict.evaluate(shadow,tape,end);
            if(a<=0||b<=0)return false;
            first.push_back(a);second.push_back(b);
            full_eval+=eql?1:2;
        }
        iota(per.begin(),per.end(),0);
        stable_sort(per.begin(),per.end(),[&](int a,int b){return first[a]<first[b];});
        for(int i=0;i<36;++i)rx[per[i]]=i;
        stable_sort(per.begin(),per.end(),[&](int a,int b){return second[a]<second[b];});
        for(int i=0;i<36;++i)ry[per[i]]=i;
        stable_sort(per.begin(),per.end(),[&](int a,int b){
            int ma=max(rx[a],ry[a]),mb=max(rx[b],ry[b]);
            return pair{ma,rx[a]+ry[a]}<pair{mb,rx[b]+ry[b]};
        });
        if(strata)for(int j=0;j<4;++j)shuffle(per.begin()+9*j,per.begin()+9*(j+1),rng);
        else shuffle(per.begin(),per.end(),rng);
        for(int k=0;k<5;++k)for(int j=0;j<4;++j){
            const int i=per[9*j+k];
            y.push_back(first[i]);zeta.push_back(second[i]);
            tapes.push_back(move(all[i]));
        }
        if(getenv("AHC054_DUAL_REVERSE_WITNESS")){
            // Reorder within each screening band, keeping every Arm's
            // tape and both reference scores indivisible.
            for(auto [l,r]:array<pair<int,int>,3>{{{0,4},{4,12},{12,20}}}){
                reverse(tapes.begin()+l,tapes.begin()+r);
                reverse(y.begin()+l,y.begin()+r);
                reverse(zeta.begin()+l,zeta.begin()+r);
            }
        }
        return true;
    }
    Result differences(const vector<int>& x,const vector<int>& target,int count) const{
        assert(int(x.size())>=count&&int(target.size())>=count);
        Result r;vector<int> del;
        for(int j=0;j<count;++j){
            int d=x[j]-target[j];
            r.dose+=d;r.min_pair=min(r.min_pair,d);r.wins+=d>=0;
            r.catastrophic+=-d>max(300,52*target[j]/100);
            del.push_back(d);
        }
        ranges::sort(del);
        r.q25=del[max(0,count/4-1)];
        r.lower_sum=accumulate(del.begin(),del.begin()+max(1,count/4),0);
        return r;
    }
    bool evaluate(E& e,int count,Clock::time_point end){
        for(int i=e.values.size();i<count;++i){
            int v=fict.evaluate(e.board,tapes[i],end);
            if(v<=0)return false;
            e.values.push_back(v);++full_eval;
        }
        auto a=differences(e.values,y,count),b=differences(e.values,zeta,count);
        e.average=min(1.0*a.dose/accumulate(y.begin(),y.begin()+count,0),
                       1.0*b.dose/accumulate(zeta.begin(),zeta.begin()+count,0));
        return true;
    }
    vector<E> roll_pool(vector<vector<int>> source,const int flavor,Clock::time_point end){
        vector<E> pool;
        stable_sort(source.begin(),source.end(),[](const auto& a,const auto& b){return a.size()>b.size();});
        for(int i=0;i<112&&int(pool.size())<46&&!source.empty();++i){
            if(Clock::now()>=end)break;
            auto& path=source[(i<23?i:7*i)%source.size()];
            vector<char> t(z);
            for(int v:path)t[v]=1;
            fold54::fill_board(p,path,t,i+flavor,i%5!=2);
            if(t==prior||t==shadow||any_of(pool.begin(),pool.end(),[&](const auto& e){return e.board==t;}))continue;
            assert(fold54::tree(p,t,int(path.size())-1));
            pool.push_back({move(t),{},int(path.size())-1,flavor,0});
        }
        return pool;
    }
    vector<E> sort_stages(vector<E> w,Clock::time_point end){
        for(auto [cap,remain]:array<pair<int,int>,3>{{{4,16},{12,7},{20,7}}}){
            for(auto& e:w)evaluate(e,cap,end);
            stable_sort(w.begin(),w.end(),[](const E& a,const E& b){return a.average>b.average;});
            if(w.size()>size_t(remain))w.resize(remain);
        }
        return w;
    }
    vector<char> select(vector<E>& w,int rule){
        // 0: paired mean; 1/2: Q25 above zero versus old/both; 3: paired
        // mean plus separate worst catastrophic check; 4: average and
        // conditional lower-quartile expectation have equal weight.
        const E* choice=nullptr;
        long long best=0;
        for(auto& entry:w){
            const auto a=differences(entry.values,y,20);
            const auto b=differences(entry.values,zeta,20);
            if(min(a.dose,b.dose)<20*8)continue;
            if((rule==1||rule==2) && (a.catastrophic>0||a.q25<0))continue;
            if(rule==2 && (b.catastrophic>0||b.q25<0))continue;
            if(rule>=3&&(a.catastrophic>0||b.catastrophic>0))continue;
            if(rule!=4)return entry.board;
            // 20*mean(d) + 20*mean(five lowest d).
            const long long u=min(a.dose+4*a.lower_sum,b.dose+4*b.lower_sum);
            if(u>best){best=u;choice=&entry;}
        }
        return choice?choice->board:shadow;
    }
};
}
namespace basis54 {
struct Move {
    int add=-1,cut=-1,dist=0,span=0,activate=0;
    int potential=0,rank=0;
    int heuristic=0,rev=0;
    int agency=0;
    array<int,20> score{};
};
struct Explorer {
    Problem& p;
    vector<char> base;
    vector<int> par,ds,dg,sizes,tin,tout,degree;
    vector<vector<int>> child;
    vector<FastFictional::MotionTrace> traces;
    vector<int> score;
    vector<vector<int>> tapes;
    vector<char> open;
    int P;
    mt19937 rn{3516291171};
    RouteFictional sim;
    long long shared=0,evals=0,crosschecks=0;
    Explorer(Problem& p,vector<char> x)
     :p(p),base(move(x)),par(base.size(),-1),ds(base.size(),-1),dg(base.size(),-1),sizes(base.size()),tin(base.size(),-1),
      tout(base.size(),-1),degree(base.size()),child(base.size()),traces(20),score(20,-1),tapes(20,vector<int>(base.size())),
      open(base.size()),P(0),sim(p) {
        int at=0;
        auto dfs=[&](auto self,int v,int parent,int d)->void{
            par[v]=parent;ds[v]=d;tin[v]=at++;
            for(int u:p.adj[v])if(base[u]){
                ++degree[v];
                if(u!=parent){child[v].push_back(u);self(self,u,v,d+1);}
            }
            tout[v]=at;
        };
        dfs(dfs,p.start,-1,0);
        P=ds[p.goal];assert(P>0&&fold54::tree(p,base,P));
        auto dfsgoal=[&](auto self,int v,int prev,int d)->void{
            dg[v]=d;
            for(int u:p.adj[v])if(base[u]&&u!=prev)self(self,u,v,d+1);
        };
        dfsgoal(dfsgoal,p.goal,-1,0);
        for(auto& t:tapes){
            iota(t.begin(),t.end(),0);t.erase(t.begin()+p.start);shuffle(t.begin(),t.end(),rn);
        }
    }
    bool ancestor(int v,int u)const{return tin[v]<=tin[u]&&tin[u]<tout[v];}
    int convert(int v)const {return v<0?-1:(v/sim.w-1)*p.n+(v%sim.w-1);}
    bool prepare(const Clock::time_point end) {
        for(int i=0;i<20;++i){
            score[i]=sim.evaluate(base,tapes[i],end,nullptr,-1,-1,nullptr,-1,true,&traces[i]);
            if(score[i]<=0)return false;
        }
        return true;
    }
    int first(const Move& m,int i) const{
        const auto& tr=traces[i];
        return min(tr.seen_at[sim.pad[m.add]],tr.seen_at[sim.pad[m.cut]]);
    }
    int suffix(const Move& m,int i,Clock::time_point end) {
        int f=first(m,i);++evals;
        if(f==INT_MAX){shared+=score[i];return score[i];}
        const auto& tr=traces[i];
        vector<char> known(base.size());
        for(int u=0;u<int(base.size());++u)if(tr.seen_at[sim.pad[u]]<f) known[u]=1+!open[u];
        const int after=sim.evaluate(open,tapes[i],end,&known,convert(tr.position[f]),convert(tr.target[f]),
                                     nullptr,-1,true,nullptr,tr.cursor[f]);
        shared+=f;
        if(after<0)return after;
        return f+after;
    }
    int evaluate(Move& m,int count,Clock::time_point until,bool exact){
        open=base;open[m.add]=1;open[m.cut]=0;
        assert(fold54::tree(p,open,m.dist));
        int total=0;
        for(int i=0;i<count;++i){
            if(m.score[i]==0){
                int x=suffix(m,i,until);if(x<0)return INT_MIN;
                if(exact&&i%3==0){
                    ++crosschecks;
                    assert(x==sim.evaluate(open,tapes[i],until));
                }
                m.score[i]=x;
            }
            total+=m.score[i]-score[i];
        }
        return total;
    }
    void metadata(Move& m)const {
        for(int i=0;i<5;++i){
            int t=first(m,i);
            if(t<score[i]){
                ++m.activate;
                m.potential+=100*t/max(1,score[i]);
            }else m.potential+=100;
        }
        m.heuristic=3*m.span+4*(m.dist-P)+m.potential*(2+(m.span&1));
    }
    vector<Move> exchange()const{
        vector<Move> pool;
        for(int r=0;r<int(base.size());++r)if(p.empty[r]&&!base[r]){
            array<int,4> b{};
            int N=0;
            for(int u:p.adj[r])if(base[u])b[N++]=u;
            if(N!=2)continue;
            const int u=b[0],v=b[1];
            int a=u,c=v;
            vector<int> path;
            while(a!=c){
                if(ds[a]>ds[c]){path.push_back(a);a=par[a];}
                else {path.push_back(c);c=par[c];}
            }
            path.push_back(a);
            const int len=path.size();
            if(len<12)continue;
            for(int f:path)if(f!=p.start&&f!=p.goal&&f!=u&&f!=v&&degree[f]==2){
                int D=P;
                if(ds[f]+dg[f]==P){
                    int in=ancestor(f,u)?u:v,other=in^u^v;
                    assert(ancestor(f,in)&&!ancestor(f,other));
                    D=ds[other]+2+dg[in];
                }
                if(D*100<P*90)continue;
                Move move{r,f,D,len};
                metadata(move);
                if(move.activate)pool.push_back(move);
            }
        }
        return pool;
    }
    vector<Move> leaves()const{
        vector<int> tips;
        for(int u=0;u<int(base.size());++u)if(base[u]&&degree[u]==1&&u!=p.start&&u!=p.goal)tips.push_back(u);
        vector<Move> pool;
        for(int r=0;r<int(base.size());++r)if(p.empty[r]&&!base[r]){
            int a=-1,N=0;
            for(int u:p.adj[r])if(base[u])a=u,++N;
            if(N!=1||a==p.goal)continue;
            for(int cut:tips)if(cut!=a){
                Move move{r,cut,P,abs(ds[a]-ds[cut])};
                metadata(move);
                if(move.activate)pool.push_back(move);
            }
        }
        return pool;
    }
    vector<Move> presample(vector<Move> a,int cap){
        // Shape diversity matters: a set with 50 variants of the same
        // missing bridge is not equivalent to 50 physical opportunities.
        stable_sort(a.begin(),a.end(),[](auto& x,auto& y){return x.heuristic>y.heuristic;});
        vector<Move> out;
        vector<int> quota(base.size()),other(base.size());
        for(auto& v:a)if(quota[v.add]<2&&other[v.cut]<3){
            out.push_back(v);++quota[v.add];++other[v.cut];
            if(int(out.size())>=cap*2/3)break;
        }
        shuffle(a.begin(),a.end(),rn);
        for(auto& v:a)if(quota[v.add]<3&&other[v.cut]<5&&none_of(out.begin(),out.end(),[&](auto& o){return o.add==v.add&&o.cut==v.cut;})){
            out.push_back(v);++quota[v.add];++other[v.cut];
            if(int(out.size())>=cap)break;
        }
        return out;
    }
    Move race(vector<Move> bank,Clock::time_point until,bool exact){
        Move best;
        for(auto [cnt,keep]:array<pair<int,int>,3>{{{4,12},{9,5},{20,2}}}){
            for(auto& v:bank)v.rank=evaluate(v,cnt,until,exact);
            stable_sort(bank.begin(),bank.end(),[](auto a,auto b){return a.rank>b.rank;});
            if(bank.empty()||bank.front().rank<0)return best;
            if(bank.size()>size_t(keep))bank.resize(keep);
        }
        for(auto& v:bank){
            int large=0,maxbad=0;
            for(int i=0;i<20;++i){
                int lost=score[i]-v.score[i];
                large+=lost>270&&lost*100>score[i]*40;
                maxbad=max(maxbad,lost);
            }
            if(large<=1&&v.rank>=max(120,accumulate(score.begin(),score.end(),0)/35))return v;
        }
        return best;
    }
};
}
namespace local_shadow54{
struct Summary{int candidates=0,evals=0;long long prefix_steps=0;};
static vector<basis54::Move> bank(basis54::Explorer& e,vector<basis54::Move> a,Clock::time_point until,Summary& s){
    s.candidates=a.size();a=e.presample(move(a),64);
    const long long n=e.evals,pre=e.shared;
    for(auto [count,keep]:array<pair<int,int>,3>{{{4,14},{9,7},{20,7}}}){
        for(auto& v:a)v.rank=e.evaluate(v,count,until,false);
        stable_sort(a.begin(),a.end(),[](const auto& x,const auto& y){return x.rank>y.rank;});
        if(a.size()>size_t(keep))a.resize(keep);
    }
    s.evals=e.evals-n;s.prefix_steps=e.shared-pre;return a;
}
static int count_safe(basis54::Explorer& e,const basis54::Move& m,
                      const vector<char>& grid){
    MaskedBfsWorkspace w(grid.size());
    w.run(e.p.adj,e.p.goal,[&](int i){return grid[i];});
    int guaranteed=0;
    for(int i=0;i<20;++i){
        int t=e.first(m,i);
        if(t==INT_MAX){++guaranteed;continue;}
        int current=e.convert(e.traces[i].position[t]);
        int suffix=w.distance(current);
        assert(suffix>=0);
        // This is only a lower bound for an artificial tape with a known
        // equal prefix, not a lower bound on the real judge's relative gain.
        if(20*(e.score[i]-t-suffix)<=max(6000,8*e.score[i]))++guaranteed;
    }
    return guaranteed;
}
static basis54::Move select(basis54::Explorer& e,const vector<basis54::Move>& a,int mode){
    basis54::Move best;
    int value=0;
    const int total=accumulate(e.score.begin(),e.score.end(),0);
    for(auto& v:a){
        if(v.rank<max(160,total/40))continue;
        array<int,20> d{};
        int large=0;
        for(int i=0;i<20;++i){d[i]=v.score[i]-e.score[i];large+=-d[i]>max(300,e.score[i]*52/100);}
        if(large>0)continue;
        std::sort(d.begin(),d.end());
        int u=v.rank;
        if(mode==1)u+=4*accumulate(d.begin(),d.begin()+5,0);
        if(mode==2){
            auto grid=e.base;grid[v.add]=1;grid[v.cut]=0;
            int safe=count_safe(e,v,grid);
            if(safe<18)continue;
        }
        if(u>value){value=u;best=v;}
    }
    return best;
}
}
#ifndef AHC054_SHADOW_MODE
#define AHC054_SHADOW_MODE 3
#endif
#ifndef AHC054_SHADOW_MS
#define AHC054_SHADOW_MS 1470
#endif
namespace shadow_live54 {
struct Metrics{
    int progressed=0,prepared=0,complete=0,paired=0,kept=0,r=-1,f=-1,pool=0,shadow_tapes=0;
    long long visits=0;
    double shadow_ms=0;
};
static vector<char> solve(Problem& p,Clock::time_point origin,Metrics& m){
    vector<char> old;
    vector<vector<int>> originals,bonus;
    confirmed54::Data d;
    auto shadow=confirmed54::pick(p,origin,d,&old,&originals,&bonus);
    m.shadow_tapes=d.finish;
    m.shadow_ms=chrono::duration<double,milli>(Clock::now()-origin).count();
    if(AHC054_SHADOW_MODE==0)return shadow;
    const auto deadline=origin+chrono::milliseconds(AHC054_SHADOW_MS);
    if(Clock::now()+chrono::milliseconds(105)>=deadline)return shadow;
    if(AHC054_SHADOW_MODE==2){
        dual54::Study ex(p,shadow,shadow);
        if(!ex.prepare(true,deadline-chrono::milliseconds(115))){
            m.paired=ex.full_eval;m.visits=ex.fict.visits;return shadow;
        }
        auto choices=ex.roll_pool(move(originals),201,min(deadline-chrono::milliseconds(90),Clock::now()+chrono::milliseconds(55)));
        if(choices.size()>55)choices.resize(55);
        m.pool=choices.size();
        for(auto [count,keep,reserve]:array<array<int,3>,3>{{{4,14,115},{12,7,54},{20,7,0}}}){
            const auto until=deadline-chrono::milliseconds(reserve);
            vector<dual54::E> next;
            for(auto& e:choices)if(Clock::now()<until&&ex.evaluate(e,count,until))next.push_back(move(e));
            m.paired=ex.full_eval;m.visits=ex.fict.visits;m.progressed=count;
            if(next.empty())return shadow;
            stable_sort(next.begin(),next.end(),[](const auto& a,const auto& b){return a.average>b.average;});
            if(int(next.size())>keep)next.resize(keep);
            choices=move(next);
        }
        m.complete=choices.size();
        auto out=ex.select(choices,4);m.kept=out!=shadow;
        return out;
    }
    basis54::Explorer e(p,shadow);
    if(!e.prepare(deadline-chrono::milliseconds(110)))return shadow;
    m.prepared=20;
    auto proposals=AHC054_SHADOW_MODE==1?e.leaves():e.exchange();
    m.pool=proposals.size();
    auto choices=e.presample(move(proposals),64);
    for(auto [count,keep,reserve]:array<array<int,3>,3>{{{4,14,105},{9,7,48},{20,7,0}}}){
        const auto until=deadline-chrono::milliseconds(reserve);
        vector<basis54::Move> next;
        for(auto& v:choices){
            if(Clock::now()>=until)break;
            v.rank=e.evaluate(v,count,until,false);
            if(v.rank!=INT_MIN)next.push_back(v);
        }
        m.paired=e.evals;m.visits=e.sim.visits;m.progressed=count;
        if(next.empty())return shadow;
        stable_sort(next.begin(),next.end(),[](const auto& a,const auto& b){return a.rank>b.rank;});
        if(int(next.size())>keep)next.resize(keep);
        choices=move(next);
    }
    m.complete=choices.size();
    const int mode=AHC054_SHADOW_MODE==4?0:1;
    const auto v=local_shadow54::select(e,choices,mode);
    if(v.add>=0){
        shadow[v.add]=1;shadow[v.cut]=0;assert(fold54::tree(p,shadow,v.dist));
        m.kept=1;m.r=v.add;m.f=v.cut;
    }
    return shadow;
}
}
int main(){
    const auto begin=Clock::now();
    ios::sync_with_stdio(false);cin.tie(nullptr);
    Problem p;p.read();
    shadow_live54::Metrics m;auto board=shadow_live54::solve(p,begin,m);
#ifdef AHC054_SHADOW_TRACE
    const auto ms=chrono::duration<double,milli>(Clock::now()-begin).count();
    cerr<<"BASIS "<<AHC054_SHADOW_MODE<<' '<<m.shadow_tapes<<' '<<m.kept<<' '<<m.r<<' '<<m.f
        <<' '<<m.complete<<' '<<m.paired<<' '<<m.pool<<' '<<ms<<'\n';
    cerr<<"LOCALTIME "<<m.shadow_ms<<' '<<(ms-m.shadow_ms)<<' '<<m.prepared<<' '<<m.progressed<<' '<<m.visits<<'\n';
#endif
    int y,x,q;
    if(!(cin>>y>>x>>q))return 0;
    for(int i=0,u,v;i<q;++i)cin>>u>>v;
    vector<int> walls;
    for(int u=0;u<p.n*p.n;++u)if(p.empty[u]&&!board[u])walls.push_back(u);
    output_action(p,walls);
    if(!(cin>>y>>x>>q)||y*p.n+x==p.goal)return 0;
    for(int i=0,u,v;i<q;++i)cin>>u>>v;
    cout<<"-1\n"<<flush;
    return 0;
}
