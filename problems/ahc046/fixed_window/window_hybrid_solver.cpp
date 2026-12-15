#pragma GCC optimize("O3")
// Frozen baseline: https://github.com/tokotoko7777/ahc-workspace/blob/8c258bffae710ee7b3764fa8f0da9e95d59a4f6d/problems/ahc046/main.cpp
#include <bits/stdc++.h>
// Source: https://github.com/tokotoko7777/ahc-workspace/blob/8c258bffae710ee7b3764fa8f0da9e95d59a4f6d/library/static-slide-grid.hpp
#include <array>
#include <cassert>
#include <vector>

// Movement endpoints among static blockers, flattened row-major.
// Direction order is U, D, L, R. -1 denotes no adjacent passable
// step; a valid slide with no movement has the original index.
struct StaticSlideGrid {
  int h,w;
  std::vector<std::array<int,4>> step,stop;
  StaticSlideGrid(int h,int w,const std::vector<unsigned char>& wall)
      :h(h),w(w),step(h*w),stop(h*w){
    assert(h>0&&w>0&&int(wall.size())==h*w);
    const int dr[]{-1,1,0,0},dc[]{0,0,-1,1};
    for(int r=0;r<h;++r)for(int c=0;c<w;++c){
      int p=r*w+c;
      step[p].fill(-1);stop[p].fill(-1);
      if(wall[p])continue;
      for(int d=0;d<4;++d){
        int y=r+dr[d],x=c+dc[d];
        if(0<=y&&y<h&&0<=x&&x<w&&!wall[y*w+x])step[p][d]=y*w+x;
      }
    }
    for(int d=0;d<4;++d){
      for(int y=0;y<h;++y)for(int x=0;x<w;++x){
        int r=d==1?h-1-y:y,c=d==3?w-1-x:x,p=r*w+c;
        if(wall[p])continue;
        const int q=step[p][d];
        stop[p][d]=q<0?p:stop[q][d];
      }
    }
  }
};
using namespace std;
#ifndef AHC046_CROSS
#define AHC046_CROSS 1
#endif
#ifndef AHC046_BLOCK
#define AHC046_BLOCK 1
#endif
namespace {
using Clock=chrono::steady_clock;
using Action=pair<char,int>;
using Path=vector<Action>;
constexpr int INF=1000000;
struct Problem{
  int n,m;
  vector<int> target;
  vector<char> goal;
  void read(){
    cin>>n>>m;
    target.resize(m);goal.resize(n*n);
    for(int& p:target){int r,c;cin>>r>>c;p=r*n+c;goal[p]=true;}
  }
  int adjacent(int p,int d)const{
    const int r=p/n+(d==0?-1:d==1?1:0),c=p%n+(d==2?-1:d==3?1:0);
    return 0<=r&&r<n&&0<=c&&c<n?r*n+c:-1;
  }
  struct BFS{
    vector<int> dist,prev,direction;
    vector<char> type;
    Path trace(int t)const{
      assert(dist[t]<INF);
      Path p;
      for(int v=t;prev[v]>=0;v=prev[v])p.emplace_back(type[v],direction[v]);
      reverse(p.begin(),p.end());return p;
    }
  };
  BFS explore(const StaticSlideGrid& grid,int start)const{
    const int v=n*n;
    BFS s{vector<int>(v,INF),vector<int>(v,-1),vector<int>(v),vector<char>(v)};
    vector<int> q{start};
    s.dist[start]=0;
    for(int i=0;i<int(q.size());++i){
      int a=q[i];
      auto visit=[&](int b,char op,int dir){
        if(b<0||s.dist[b]<INF)return;
        s.dist[b]=s.dist[a]+1;
        s.prev[b]=a;s.type[b]=op;s.direction[b]=dir;q.push_back(b);
      };
      for(int d=0;d<4;++d){visit(grid.step[a][d],'M',d);visit(grid.stop[a][d],'S',d);}
    }
    return s;
  }
  Path compute(bool use_block,Clock::time_point deadline)const{
    vector<unsigned char> wall(n*n);
    Path answer;
    for(int i=1;i<m;++i){
      int start=target[i-1],end=target[i],next=i+1<m?target[i+1]:-1;
      StaticSlideGrid grid(n,n,wall);
      auto origin=explore(grid,start);
      if(origin.dist[end]>=INF)return {};
      auto incumbent=origin.trace(end);
      int best_cost=origin.dist[end]+(next<0?0:explore(grid,end).dist[next]);
      int chosen=-1;
      if(use_block&&Clock::now()<deadline){
        vector<int> alter;
        for(int q:{end,next})if(q>=0)
          for(int d=0;d<4;++d)if(int p=adjacent(q,d);p>=0&&!goal[p])alter.push_back(p);
        for(int p=0;p<n*n;++p)if(wall[p])alter.push_back(p);
        sort(alter.begin(),alter.end());
        alter.erase(unique(alter.begin(),alter.end()),alter.end());
        for(int b:alter){
          wall[b]^=1;
          StaticSlideGrid g2(n,n,wall);
          int look=next<0?0:explore(g2,end).dist[next];
          for(int k=0;k<4;++k){
            int p=adjacent(b,k);
            if(p<0||wall[p]||origin.dist[p]>=INF||origin.dist[p]+1+look>=best_cost)continue;
            auto bin=explore(g2,p);
            if(bin.dist[end]>=INF)continue;
            int length=origin.dist[p]+1+bin.dist[end]+look;
            if(length>=best_cost)continue;
            best_cost=length;chosen=b;
            incumbent=origin.trace(p);
            incumbent.emplace_back('A',k^1);
            auto tail=bin.trace(end);
            incumbent.insert(incumbent.end(),tail.begin(),tail.end());
          }
          wall[b]^=1;
        }
      }
      if(chosen>=0)wall[chosen]^=1;
      answer.insert(answer.end(),incumbent.begin(),incumbent.end());
    }
    return answer;
  }
  struct Choice{int changed=-1,look=0;Path path;};
  vector<Choice> choices(vector<unsigned char>& wall,int i,int& checks,Clock::time_point deadline)const{
    const int start=target[i-1],end=target[i],next=i+1<m?target[i+1]:-1;
    StaticSlideGrid grid(n,n,wall);
    auto root=explore(grid,start);
    vector<Choice> options;
    if(root.dist[end]<INF)
      options.push_back({-1,next<0?0:explore(grid,end).dist[next],root.trace(end)});
    vector<int> alter;
    for(int q:{end,next})if(q>=0)
      for(int d=0;d<4;++d)if(int b=adjacent(q,d);b>=0&&!goal[b])alter.push_back(b);
    for(int b=0;b<n*n;++b)if(wall[b])alter.push_back(b);
    sort(alter.begin(),alter.end());alter.erase(unique(alter.begin(),alter.end()),alter.end());
    for(int b:alter){
      if(Clock::now()>=deadline)break;
      ++checks;
      wall[b]^=1;
      StaticSlideGrid g2(n,n,wall);
      int look=next<0?0:explore(g2,end).dist[next];
      int best=INF,where=-1,move=-1;
      Path suf;
      for(int d=0;d<4;++d){
        int p=adjacent(b,d);
        if(p<0||wall[p]||root.dist[p]+1>=best)continue;
        auto finish=explore(g2,p);
        int total=root.dist[p]+1+finish.dist[end];
        if(total<best){best=total;where=p;move=d^1;suf=finish.trace(end);}
      }
      if(where>=0){
        auto seq=root.trace(where);
        seq.emplace_back('A',move);seq.insert(seq.end(),suf.begin(),suf.end());
        options.push_back({b,look,std::move(seq)});
      }
      wall[b]^=1;
    }
    return options;
  }
  Path beam(Path incumbent,Clock::time_point deadline,int& checks)const{
    constexpr int width=8;
    struct State{vector<unsigned char> wall;Path past;int rank;};
    vector<State> pool{{vector<unsigned char>(n*n),{},0}};
    for(int i=1;i<m;++i){
      vector<State> next;
      for(auto& s:pool){
        if(Clock::now()>=deadline)return incumbent;
        for(auto& c:choices(s.wall,i,checks,deadline)){
          int len=int(s.past.size()+c.path.size());
          if(c.look>=INF||len>=int(incumbent.size()))continue;
          State t{s.wall,s.past,3*len+2*c.look};
          if(c.changed>=0)t.wall[c.changed]^=1;
          t.past.insert(t.past.end(),c.path.begin(),c.path.end());
          next.push_back(std::move(t));
        }
      }
      sort(next.begin(),next.end(),[](const State& a,const State& b){
        return pair{a.rank,a.past.size()}<pair{b.rank,b.past.size()};
      });
      pool.clear();
      for(auto& s:next){
        if(int(pool.size())>=width)break;
        if(any_of(pool.begin(),pool.end(),[&](const State& p){return p.wall==s.wall;}))continue;
        pool.push_back(std::move(s));
      }
      if(pool.empty())return incumbent;
    }
    return std::move(pool.front().past);
  }
  Path multi(Path incumbent,Clock::time_point deadline,int& checks)const{
    for(int lambda:{0,1,2,3,4,6,8,11}){
      vector<unsigned char> wall(n*n);
      Path past;
      for(int i=1;i<m;++i){
        if(Clock::now()>=deadline)return incumbent;
        auto options=choices(wall,i,checks,deadline);
        auto rank=[&](const Choice& a){return pair{3*int(a.path.size())+lambda*a.look,int(a.path.size())};};
        auto best=min_element(options.begin(),options.end(),[&](const Choice& a,const Choice& b){
          if((a.look<INF)!=(b.look<INF))return a.look<INF;
          return rank(a)<rank(b);
        });
        if(best==options.end()||best->look>=INF){past.clear();break;}
        if(best->changed>=0)wall[best->changed]^=1;
        past.insert(past.end(),best->path.begin(),best->path.end());
      }
      if(!past.empty()&&past.size()<incumbent.size())incumbent=std::move(past);
    }
    return incumbent;
  }

};
}

#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <chrono>
#include <cstdint>
#include <limits>
#include <optional>
#include <tuple>
#include <utility>
#include <vector>

namespace frozen_window {
constexpr int H=20,V=H*H,BAD=V,FAR=30000;
using Clock=std::chrono::steady_clock;
using Rows=std::array<uint32_t,H>;
using Action=std::pair<char,int>;
using Path=std::vector<Action>;
constexpr int offset[4]={-H,H,-1,1};

inline int adjacent(int p,int d) {
    if((d==0&&p<H)||(d==1&&p>=V-H)||(d==2&&p%H==0)||(d==3&&p%H==H-1)) return BAD;
    return p+offset[d];
}
inline bool blocked(const Rows& w,int p) {
    return ((w[p/H]>>(p%H))&1u)!=0;
}
inline void flip(Rows& w,int p) {w[p/H]^=1u<<(p%H);}

struct Grid {
    Rows rows{},cols{};
    std::array<std::array<uint16_t,8>,V> edge{};
    static constexpr uint32_t full=(1u<<H)-1;
    static int before(uint32_t word,int p) {
        word&=(1u<<p)-1;
        return word?31-std::countl_zero(word):-1;
    }
    static int after(uint32_t word,int p) {
        word&=full&~((1u<<(p+1))-1);
        return word?std::countr_zero(word):H;
    }
    void horizontal(int r) {
        const auto w=rows[r];
        for(int c=0;c<H;++c) {
            auto& e=edge[r*H+c];
            if(w>>c&1u) {e[4]=e[5]=e[6]=e[7]=BAD;continue;}
            const int lo=before(w,c), hi=after(w,c);
            e[4]=(lo==c-1)?BAD:r*H+c-1;
            e[5]=r*H+lo+1;
            e[6]=(hi==c+1)?BAD:r*H+c+1;
            e[7]=r*H+hi-1;
        }
    }
    void vertical(int c) {
        const auto w=cols[c];
        for(int r=0;r<H;++r) {
            auto& e=edge[r*H+c];
            if(w>>r&1u) {e[0]=e[1]=e[2]=e[3]=BAD;continue;}
            const int lo=before(w,r),hi=after(w,r);
            e[0]=(lo==r-1)?BAD:(r-1)*H+c;
            e[1]=(lo+1)*H+c;
            e[2]=(hi==r+1)?BAD:(r+1)*H+c;
            e[3]=(hi-1)*H+c;
        }
    }
    void reset(const Rows& r) {
        rows=r;cols.fill(0);
        for(int i=0;i<H;++i) {
            for(uint32_t x=rows[i];x;x&=x-1) cols[std::countr_zero(x)]|=1u<<i;
            horizontal(i);
        }
        for(int j=0;j<H;++j) vertical(j);
    }
    void toggle(int p) {
        const int r=p/H,c=p%H;
        rows[r]^=1u<<c;
        cols[c]^=1u<<r;
        horizontal(r);vertical(c);
    }

    int early_distance(int start,int end) const {
        if(start==end)return 0;
        std::array<uint16_t,V+1> dist;
        dist.fill(FAR);dist[BAD]=0;
        std::array<uint16_t,V> q;
        int head=0,tail=1;
        q[0]=start;dist[start]=0;
        while(head<tail) {
            int p=q[head++],d=dist[p]+1;
            for(int v:edge[p]) if(dist[v]==FAR) {
                if(v==end) return d;
                dist[v]=d;q[tail++]=v;
            }
        }
        return FAR;
    }
    struct Forward {
        std::array<uint16_t,V+1> dist{},prev{},op{};
        Path trace(int p) const {
            assert(p!=BAD&&dist[p]<FAR);
            Path res;
            while(prev[p]!=BAD) {
                res.emplace_back((op[p]&1)?'S':'M',op[p]/2);
                p=prev[p];
            }
            std::reverse(res.begin(),res.end());
            return res;
        }
    };
    Forward from(int start) const {
        Forward a;
        a.dist.fill(FAR);a.dist[BAD]=0;
        std::array<uint16_t,V> q;
        int head=0,tail=1;
        q[0]=start;a.dist[start]=0;a.prev[start]=BAD;
        while(head<tail) {
            int p=q[head++],d=a.dist[p]+1;
            for(int j=0;j<8;++j) {
                int v=edge[p][j];
                if(a.dist[v]!=FAR) continue;
                a.dist[v]=d;a.prev[v]=p;a.op[v]=j;
                q[tail++]=v;
            }
        }
        return a;
    }
    std::array<uint16_t,V+1> to(int end) const {
        std::array<uint16_t,V+1> dist;
        dist.fill(FAR);dist[BAD]=0;
        if(blocked(rows,end)) return dist;
        std::array<uint16_t,V> q;
        std::array<std::array<bool,V>,2> expanded{};
        int head=0,tail=1;
        q[0]=end;dist[end]=0;
        while(head<tail) {
            const int v=q[head++],d=dist[v]+1;
            auto add=[&](int x) {
                if(dist[x]==FAR) {dist[x]=d;q[tail++]=x;}
            };
            for(int i=0;i<4;++i) {
                add(edge[v][2*i]); // Moves are reversible.
                if(edge[v][2*i+1]!=v || expanded[i/2][v]) continue;
                const int opposite=edge[v][2*(i^1)+1];
                expanded[i/2][v]=expanded[i/2][opposite]=true;
                // Only corridor endpoints admit incoming slides. The first
                // endpoint dequeued already reaches every position in its
                // corridor as cheaply as a later opposite endpoint could.
                if(opposite!=v) {
                    for(int p=v;;) {
                        p+=offset[i^1];add(p);
                        if(p==opposite) break;
                    }
                }
            }
        }
        return dist;
    }
    Path toward(int a,int b,const std::array<uint16_t,V+1>& dist) const {
        assert(dist[a]<FAR && dist[b]==0);
        Path out;
        while(a!=b) {
            for(int j=0;j<8;++j) {
                int c=edge[a][j];
                if(c!=BAD&&dist[c]+1==dist[a]) {
                    out.emplace_back((j&1)?'S':'M',j/2);
                    a=c;break;
                }
                assert(j!=7);
            }
        }
        return out;
    }
};

struct Snapshots {
    std::vector<Rows> layout;
    std::vector<int> cut;
    explicit Snapshots(const std::vector<int>& goal,const Path& commands) {
        Rows w{};
        layout.emplace_back(w);cut.push_back(0);
        int p=goal[0],j=1;
        for(int t=0;t<int(commands.size());++t) {
            const auto [op,d]=commands[t];
            int x=adjacent(p,d);
            if(op=='A') {
                assert(x!=BAD);flip(w,x);continue;
            }
            if(op=='M') {
                assert(x!=BAD&&!blocked(w,x));p=x;
            } else if(op=='S') {
                while(x!=BAD&&!blocked(w,x)) p=x,x=adjacent(p,d);
            } else assert(false);
            if(j<int(goal.size())&&p==goal[j]) {
                layout.push_back(w);cut.push_back(t+1);++j;
            }
        }
        assert(j==int(goal.size()));
    }
};

struct Counts {
    uint64_t windows=0,found=0,accepted=0,expanded=0,cap=0,timer=0,saved=0;
};

// Exact A* for choosing where and when to do the net edits, each once,
// between two protected checkpoints. No final board outside the window moves.
class Window {
    static constexpr int max_edits=5,max_visits=12;
    static constexpr int n_masks=1<<max_edits,n_stages=16,n_pos=512;
    static constexpr int ids=n_masks*n_stages*n_pos;
    static constexpr int state_id(int mask,int prog,int p) {return (mask*n_stages+prog)*n_pos+p;}
    struct Node {
        int stamp=0,prev=0;
        uint16_t len=0;
        uint8_t action=0;
    };
    std::vector<Node> memory=std::vector<Node>(ids);
    std::vector<Grid> by_mask=std::vector<Grid>(n_masks);
    std::array<bool,n_masks> live{};
    std::array<std::vector<uint16_t>,V> incoming;
    std::array<std::array<uint16_t,V>,max_visits+1> distance{};
    std::array<int,max_visits+1> goals{},suffix{};
    std::array<int,max_edits> edit{};
    std::array<int,V+1> is_edit{};
    std::vector<std::vector<int>> bucket;
    int run_id=0,layers=0;

    void prep_dist(const Rows& fixed) {
        for(auto& z:incoming) z.clear();
        for(int u=0;u<V;++u) if(!blocked(fixed,u)) {
            for(int d=0;d<4;++d) {
                int v=adjacent(u,d),p=u;
                if(v!=BAD&&!blocked(fixed,v)) incoming[v].push_back(u);
                while(v!=BAD&&!blocked(fixed,v)) {
                    if(v!=BAD&&is_edit[v]>=0&&p!=u) incoming[p].push_back(u);
                    p=v;v=adjacent(v,d);
                }
                if(p!=u) incoming[p].push_back(u);
            }
        }
        for(int t=1;t<=layers;++t) {
            auto& dist=distance[t];dist.fill(FAR);
            std::array<uint16_t,V> q;
            int head=0,tail=1;
            dist[goals[t]]=0;q[0]=goals[t];
            while(head<tail) {
                int v=q[head++],d=dist[v]+1;
                for(int x:incoming[v]) if(dist[x]==FAR) {dist[x]=d;q[tail++]=x;}
            }
        }
        suffix[layers]=0;
        for(int t=layers-1;t>=1;--t) suffix[t]=suffix[t+1]+distance[t+1][goals[t]];
    }
    const Grid& maze(int mask) {
        if(!live[mask]) {
            int low=std::countr_zero(uint32_t(mask));
            const Grid& parent=maze(mask&(mask-1));
            by_mask[mask]=parent;
            by_mask[mask].toggle(edit[low]);live[mask]=true;
        }
        return by_mask[mask];
    }
    int bound(int mask,int m,int p,int edits) const {
        const int rem=edits-std::popcount(uint32_t(mask));
        if(m==layers) return distance[layers][p]+rem;
        return distance[m+1][p]+suffix[m+1]+rem;
    }
public:
    std::optional<Path> solve(const std::vector<int>& target,int l,int r,const Rows& a,const Rows& b,
                              int best,Clock::time_point deadline,uint64_t work_limit,Counts& stat) {
        const int q=r-l;assert(1<=q&&q<=max_visits);
        ++stat.windows;
        layers=q;++run_id;
        Rows fixed=a;
        int n=0;
        is_edit.fill(-1);
        for(int row=0;row<H;++row) for(uint32_t mask=a[row]^b[row];mask;mask&=mask-1) {
            const int col=std::countr_zero(mask);
            if(n==max_edits) return std::nullopt;
            const int tile=row*H+col;
            assert(tile!=BAD);
            edit[n]=tile;is_edit[tile]=n++;
            fixed[row]&=~(1u<<col);
        }
        if(Clock::now()>=deadline) {++stat.timer;return std::nullopt;}
        for(int g=0;g<=q;++g) goals[g]=target[l+g];
        prep_dist(fixed);
        const int initial_lower=bound(0,0,goals[0],n);
        if(initial_lower>=best) return std::nullopt;
        live.fill(false);by_mask[0].reset(a);live[0]=true;
        bucket.resize(best);
        for(auto& x:bucket)x.clear();
        const int full=(1<<n)-1,start=state_id(0,0,goals[0]);
        const int finish=state_id(full,q,goals[q]);
        memory[start]={run_id,-1,0,0};
        bucket[initial_lower].push_back(start);
        uint64_t work=0;
        for(int f=initial_lower;f<best;++f) {
            auto& ready=bucket[f];
            while(!ready.empty()) {
                const int u=ready.back();ready.pop_back();
                const auto cur=memory[u];
                const int p=u%512,prog=u/512%16,mask=u/(512*16);
                if(cur.len+bound(mask,prog,p,n)!=f) continue;
                if(u==finish) {
                    Path out;
                    for(int v=u;memory[v].prev>=0;v=memory[v].prev) {
                        const int action=memory[v].action;
                        out.emplace_back(action>=8?'A':(action&1)?'S':'M',
                                         action>=8?action-8:action/2);
                    }
                    std::reverse(out.begin(),out.end());
                    stat.expanded+=work;++stat.found;
                    return out;
                }
                if(work>=work_limit || (((work++)&127)==0&&Clock::now()>=deadline)) {
                    if(work>=work_limit) ++stat.cap;else ++stat.timer;
                    stat.expanded+=work;return std::nullopt;
                }
                const auto& g=maze(mask);
                auto add=[&](int ns,int m,int v,int op) {
                    const int derived=cur.len+1;
                    const int s=state_id(ns,m,v);
                    auto& o=memory[s];
                    if(o.stamp==run_id&&o.len<=derived) return;
                    const int rank=derived+bound(ns,m,v,n);
                    assert(rank>=f);
                    if(rank>=best)return;
                    o={run_id,u,uint16_t(derived),uint8_t(op)};
                    bucket[rank].push_back(s);
                };
                for(int op=0;op<8;++op) {
                    int v=g.edge[p][op];if(v==BAD||v==p)continue;
                    int k=prog+(prog<q&&v==goals[prog+1]);
                    add(mask,k,v,op);
                }
                for(int d=0;d<4;++d) {
                    int e=is_edit[adjacent(p,d)];
                    if(e>=0&&(mask>>e&1)==0) add(mask|(1<<e),prog,p,8+d);
                }
            }
        }
        stat.expanded+=work;
        return std::nullopt;
    }
};

inline int edits_between(const Rows& x,const Rows& y) {
    int n=0;for(int i=0;i<H;++i)n+=std::popcount(x[i]^y[i]);
    return n;
}

inline uint64_t signature(const Rows& a,const Rows& b,const Path& path,int l,int r) {
    uint64_t h=0x243f6a8885a308d3ull;
    for(uint32_t x:a) h=(h^x)*0x100000001b3ull;
    for(uint32_t x:b) h=(h^x)*0x100000001b3ull;
    for(int i=l;i<r;++i) h=(h^(unsigned(path[i].first)*4+path[i].second))*0x100000001b3ull;
    return h;
}

template<class Seen=std::vector<std::tuple<int,int,uint64_t>>>
Path reconnect(const std::vector<int>& goal,Path answer,Clock::time_point deadline,Counts& stat) {
    Window exact;
    Snapshots s(goal,answer);
    answer.resize(s.cut.back());
    Seen seen;
    for(int pass=0;pass<2&&Clock::now()<deadline;++pass) {
        struct Trial {int l,r,key;};
        std::vector<Trial> windows;
        for(int k:{3,6,9,12}) for(int l=0;l+k<int(goal.size());++l) {
            int r=l+k,diff=edits_between(s.layout[l],s.layout[r]);
            if(diff>5) continue;
            int easy=0;
            for(int t=l;t<r;++t)
                easy+=1+(goal[t]/H!=goal[t+1]/H&&goal[t]%H!=goal[t+1]%H);
            const int slack=s.cut[r]-s.cut[l]-diff-easy;
            if(slack<1)continue;
            windows.push_back({l,r,5*slack-7*diff-k});
        }
        std::sort(windows.begin(),windows.end(),[](const Trial& a,const Trial& b){
            return std::tuple(-a.key,a.r-a.l,a.l)<std::tuple(-b.key,b.r-b.l,b.l);
        });
        int wins=0;
        for(const auto t:windows) {
            if(Clock::now()>=deadline) break;
            int l=t.l,r=t.r,begin=s.cut[l],end=s.cut[r];
            if(edits_between(s.layout[l],s.layout[r])>5)continue;
            const auto memo=std::tuple(l,r,signature(s.layout[l],s.layout[r],answer,begin,end));
            if(std::find(seen.begin(),seen.end(),memo)!=seen.end()) continue;
            seen.push_back(memo);
            auto candidate=exact.solve(goal,l,r,s.layout[l],s.layout[r],end-begin,deadline,24000,stat);
            if(!candidate)continue;
            assert(int(candidate->size())<end-begin);
            Path next;
            next.reserve(answer.size());
            next.insert(next.end(),answer.begin(),answer.begin()+begin);
            next.insert(next.end(),candidate->begin(),candidate->end());
            next.insert(next.end(),answer.begin()+end,answer.end());
            Snapshots checked(goal,next);
            next.resize(checked.cut.back());
            stat.saved+=answer.size()-next.size();
            ++stat.accepted;++wins;
            answer.swap(next);s=std::move(checked);
        }
        if(!wins)break;
    }
    return answer;
}
}

namespace sk8 {
using namespace frozen_window;
struct Fast {
    const Problem& input;
    struct Choice {int edited=-1,look;Path seq;};
    std::vector<Choice> generate(const Rows& wall,int i,Clock::time_point deadline,int& checks) const {
        const int a=input.target[i-1],b=input.target[i];
        const int c=(i+1<input.m)?input.target[i+1]:-1;
        Grid grid;grid.reset(wall);
        auto from=grid.from(a);
        std::vector<Choice> options;
        if(from.dist[b]<FAR)
            options.push_back({-1,c<0?0:grid.early_distance(b,c),from.trace(b)});
        std::vector<int> edits;
        for(int x:{b,c}) if(x>=0) for(int d=0;d<4;++d) {
            int y=frozen_window::adjacent(x,d);
            if(y!=BAD && !input.goal[y]) edits.push_back(y);
        }
        for(int row=0;row<H;++row) for(uint32_t x=wall[row];x;x&=x-1)
            edits.push_back(row*H+std::countr_zero(x));
        std::sort(edits.begin(),edits.end());
        edits.erase(std::unique(edits.begin(),edits.end()),edits.end());
        for(int x:edits) {
            if(Clock::now()>=deadline)break;
            ++checks;
            grid.toggle(x);
            const auto end=grid.to(b);
            int pick=-1,best=FAR;
            for(int d=0;d<4;++d) {
                int p=frozen_window::adjacent(x,d);
                if(p==BAD || blocked(grid.rows,p) || from.dist[p]+1+end[p]>=best)continue;
                best=from.dist[p]+1+end[p];pick=d;
            }
            if(pick>=0) {
                const int p=frozen_window::adjacent(x,pick);
                auto seq=from.trace(p);
                seq.emplace_back('A',pick^1);
                auto suffix=grid.toward(p,b,end);
                seq.insert(seq.end(),suffix.begin(),suffix.end());
                options.push_back({x,c<0?0:grid.early_distance(b,c),std::move(seq)});
            }
            grid.toggle(x);
        }
        return options;
    }
    struct RowHash {
        std::size_t operator()(const Rows& a)const noexcept {
            uint64_t h=1469598103934665603ull;
            for(auto x:a) h=(h^x)*1099511628211ull;
            return h;
        }
    };
    Path beam(Path incumbent,int width,int lambda,Clock::time_point deadline,int& checks,bool* complete=nullptr)const{
        struct State {Rows walls;Path past;int rank;};
        std::vector<State> pool(1);
        for(int i=1;i<input.m;++i) {
            std::vector<State> list;
            list.reserve(pool.size()*12);
            for(auto& state:pool) {
                if(Clock::now()>=deadline)return incumbent;
                for(auto& change:generate(state.walls,i,deadline,checks)) {
                    const int len=state.past.size()+change.seq.size();
                    if(change.look>=FAR||len>=int(incumbent.size()))continue;
                    State next{state.walls,state.past,3*len+lambda*change.look};
                    if(change.edited>=0) flip(next.walls,change.edited);
                    next.past.insert(next.past.end(),change.seq.begin(),change.seq.end());
                    list.push_back(std::move(next));
                }
            }
            std::sort(list.begin(),list.end(),[](const State& a,const State& b){
                return std::pair(a.rank,a.past.size())<std::pair(b.rank,b.past.size());
            });
            pool.clear();
            std::unordered_set<Rows,RowHash> used;
            for(auto& st:list) {
                if(int(pool.size())>=width) break;
                if(used.insert(st.walls).second)pool.push_back(std::move(st));
            }
            if(pool.empty())return incumbent;
        }
        if(complete) *complete=true;
        return std::move(pool.front().past);
    }
};
}

#ifndef SK8_ARM
#define SK8_ARM 4
#endif
#ifndef SK8_UNIT
int main() {
    const auto begin=Clock::now();
    const auto deadline=begin+chrono::milliseconds(1690);
    ios::sync_with_stdio(false);cin.tie(nullptr);
    Problem p;p.read();
    if(!cin||p.target.empty())return 1;
    auto answer=p.compute(false,deadline);
    const int empty=answer.size();
    auto stops=p.compute(true,deadline);
    if(!stops.empty()&&stops.size()<answer.size())answer=std::move(stops);
    const int greedy=answer.size();
    int checks=0,completions=0,old_checks=0;
    sk8::Fast f{p};
    if(SK8_ARM==3)answer=p.beam(std::move(answer),deadline,old_checks);
    else answer=f.beam(std::move(answer),8,2,deadline,checks);
    frozen_window::Snapshots snap(p.target,answer);
    answer.resize(snap.cut.back());
    const int warm=answer.size();
    frozen_window::Counts m;
    if(SK8_ARM==1 || SK8_ARM==4) {
        // Use the same beam, frontier settings and completed fallback.
        // Spend the final 170 ms on either more of those beams or the exact patch.
        const auto beam_deadline=deadline-chrono::milliseconds(SK8_ARM==4?170:0);
        for(auto [width,lambda]:std::vector<std::pair<int,int>>{{20,2},{32,1},{40,3},{64,2},{96,1}}) {
            if(Clock::now()>=beam_deadline)break;
            bool done=false;
            auto stronger=f.beam(answer,width,lambda,beam_deadline,checks,&done);
            if(done)++completions;
            if(stronger.size()<answer.size())answer.swap(stronger);
        }
    }
    if((SK8_ARM==2 || SK8_ARM==4) && Clock::now()<deadline) {
        answer=frozen_window::reconnect(p.target,std::move(answer),deadline,m);
    }
    if(SK8_ARM!=0&&SK8_ARM!=3) {
        frozen_window::Snapshots final(p.target,answer);
        answer.resize(final.cut.back());
    }
#ifdef SK8_DEBUG
    cerr<<"SK8 "<<empty<<' '<<greedy<<' '<<warm<<' '
        <<checks<<' '<<old_checks<<' '<<completions<<' '<<m.windows<<' '
        <<m.accepted<<' '<<m.expanded<<' '<<m.cap<<' '<<m.timer<<' '<<m.saved<<'\n';
#endif
    for(auto [op,d]:answer)cout<<op<<' '<<"UDLR"[d]<<'\n';
}
#endif
