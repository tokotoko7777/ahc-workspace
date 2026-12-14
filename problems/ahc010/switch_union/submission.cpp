#pragma GCC optimize("O3")
#include <bits/stdc++.h>

#include <algorithm>
#include <cassert>
#include <vector>

// 無向次数2以下（並列辺も可）の成分を、成分ごとのvector生成なしで列挙。
// n頂点を行き来する動的グラフでは、毎回の訪問・スタック領域を再利用する。
// links(v) は2要素の範囲。辺がなければ -1、活性頂点間で対称であること。
class DegreeTwoComponents {
 public:
  explicit DegreeTwoComponents(int n) : used_(n) { pending_.reserve(n); }

  template<class Active, class Links, class Visitor>
  void scan(Active active, Links links, Visitor visit) {
    std::fill(used_.begin(), used_.end(), 0);
    pending_.clear();
    for (int s = 0; s < int(used_.size()); ++s) {
      if (used_[s] || !active(s)) continue;
      used_[s] = 1;
      pending_.push_back(s);
      int size = 0, end_a = -1, end_b = -1;
      while (!pending_.empty()) {
        const int v = pending_.back();
        pending_.pop_back();
        ++size;
        for (int u : links(v)) {
          if (u < 0) {
            (end_a < 0 ? end_a : end_b) = v;
          } else if (!used_[u]) {
            used_[u] = 1;
            pending_.push_back(u);
          }
        }
      }
      assert((end_a < 0) == (end_b < 0));
      visit(size, end_a, end_b); // (size,-1,-1) は閉路。孤立点の両端は同じ。
    }
  }

 private:
  std::vector<unsigned char> used_;
  std::vector<int> pending_;
};

using namespace std;

#ifndef AHC010_COORDINATED
#define AHC010_COORDINATED 1
#endif
#ifndef AHC010_LIMIT_MS
#define AHC010_LIMIT_MS 1810
#endif

namespace {
constexpr int H=30, W=15, N=H*W;
using Clock=chrono::steady_clock;
constexpr int to[8][4]={{1,0,-1,-1},{3,-1,-1,0},{-1,-1,3,2},{-1,2,1,-1},
                        {1,0,3,2},{3,2,1,0},{2,-1,0,-1},{-1,3,-1,1}};
constexpr int rotate_tile[8]={1,2,3,0,5,4,7,6};
constexpr int dr[4]={0,-1,0,1}, dc[4]={-1,0,1,0};

struct Geometry {
  int segment[8][4]{};
  int endpoints[8][2][2]{};
  int size[8]{};
  Geometry() {
    for(int t=0;t<8;++t){
      std::fill_n(segment[t],4,-1);
      for(int d=0;d<4;++d) if(to[t][d]>d){
        int i=size[t]++;
        segment[t][d]=segment[t][to[t][d]]=i;
        endpoints[t][i][0]=d;endpoints[t][i][1]=to[t][d];
      }
    }
  }
};
const Geometry geo;

struct CompactPair {
  int d[2]{};
  [[gnu::always_inline]] inline int& operator[](int i){return d[i];}
  [[gnu::always_inline]] inline int operator[](int i) const{return d[i];}
  [[gnu::always_inline]] inline int* begin(){return d;}
  [[gnu::always_inline]] inline int* end(){return d+2;}
  [[gnu::always_inline]] inline const int* begin() const{return d;}
  [[gnu::always_inline]] inline const int* end() const{return d+2;}
};
struct Board {
  array<int,N> input{}, rotation{};
  int orientation[N]{}, period[N]{};
  int adj[N][4]{};
  CompactPair edges[2*N]{};
  int switch_cells[N]{},switch_count=0;
  DegreeTwoComponents scanner{2*N};

  void initialize() {
    switch_count=0;
    for(int i=0;i<N;++i){
      if(4<=input[i] && input[i]<=5)switch_cells[switch_count++]=i;
      period[i]=input[i]<4?4:2;
      for(int d=0;d<4;++d){
        int r=i/W+dr[d], c=i%W+dc[d];
        adj[i][d]=(0<=r && r<H && 0<=c && c<W) ? r*W+c : -1;
      }
    }
  }
  void store(int i,int r){
    rotation[i]=r;
    int t=input[i];
    while(r--) t=rotate_tile[t];
    orientation[i]=t;
  }
  void build_links(int i){
    int t=orientation[i];
    for(int j=0;j<geo.size[t];++j) for(int side=0;side<2;++side){
      int d=geo.endpoints[t][j][side], u=adj[i][d], next=-1;
      if(u>=0){
        int q=geo.segment[orientation[u]][d^2];
        if(q>=0) next=2*u+q;
      }
      edges[2*i+j][side]=next;
    }
  }
  void refresh(int i) {
    build_links(i);
    for(int u:adj[i]) if(u>=0) build_links(u);
  }
  pair<double,int> quality(){
    int closed=0, sq=0, link=0;
    double dominant=0;
    scanner.scan([&](int v){return v%2<geo.size[orientation[v/2]];},
                 [&](int v){return edges[v];},
                 [&](int len,int a,int b){
       sq+=len*len;
       link+=len-(a>=0);
       if(a<0) {
         closed=max(closed,len);
         dominant=max(dominant,1.04*len);
       }else{
         a/=2;b/=2;
         int dist=abs(a/W-b/W)+abs(a%W-b%W);
         dominant=max(dominant,0.97*len-0.7*dist);
       }
    });
    return {dominant + 0.00065*sq + 0.035*link, closed};
  }
  template<class Rng>
  int supports(int cell,int d,Rng& rng) const {
    array<int,4> option{};
    int t=input[cell], count=0;
    for(int r=0;r<period[cell];++r,t=rotate_tile[t]){
      if(geo.segment[t][d]>=0) option[count++]=r;
    }
    assert(count);
    return option[rng()%count];
  }
};


// Include after Board and Geometry. Exact cycle scoring on one 2x2 patch.
class ContractedPatch {
 public:
  using Rot = std::array<int,4>;
  std::array<int,4> cells;

  ContractedPatch(Board& board, int top_left)
      : cells{top_left,top_left+1,top_left+W,top_left+W+1} {
    assert(top_left/W + 1 < H && top_left%W + 1 < W);
    for (int u=0;u<4;++u) {
      int v=cells[u], t=board.input[v];
      period_[u]=board.period[v];
      for (int r=0;r<period_[u];++r,t=rotate_tile[t]) states_[u][r]=t;
      for (int d=0;d<4;++d) {
        int nxt=board.adj[v][d];
        const int inner=local(nxt);
        if (inner>=0) {
          end_[u][d]={inner,d^2,0};
          continue;
        }
        int len=0, incoming=d^2;
        while(nxt>=0){
          int x=local(nxt);
          if(x>=0){
            end_[u][d]={x,incoming,len};
            break;
          }
          int out=to[board.orientation[nxt]][incoming];
          if(out<0) break;
          ++len;
          assert(len<=2*N);
          nxt=board.adj[nxt][out];
          incoming=out^2;
        }
      }
    }
    board.scanner.scan(
        [&](int v){return local(v/2)<0 && v%2<geo.size[board.orientation[v/2]];},
        [&](int v){
          auto a=board.edges[v];
          for(int& u:a) if(u>=0 && local(u/2)>=0) u=-1;
          return a;
        },
        [&](int len,int a,int){if(a<0) keep(outside_,len);});
  }

  std::array<int,2> longest(Rot r) const {
    const std::array<int,4> types{states_[0][r[0]],states_[1][r[1]],
                                  states_[2][r[2]],states_[3][r[3]]};
    std::array<std::array<Link,2>,8> links{};
    unsigned active=0;
    for (int u=0;u<4;++u) {
      int t=types[u];
      for(int j=0;j<geo.size[t];++j) {
        const int vertex=2*u+j;
        active|=1u<<vertex;
        for(int k=0;k<2;++k) {
          auto stop=end_[u][geo.endpoints[t][j][k]];
          if(stop.tile<0) continue;
          int other=geo.segment[types[stop.tile]][stop.side];
          if(other<0) continue;
          links[vertex][k]={2*stop.tile+other,stop.length};
        }
      }
    }
    auto result=outside_;
    while(active){
      unsigned pending=active & (~active+1u);
      active^=pending;
      int size=0, weight=0;
      bool closed=true;
      while(pending){
        int v=std::countr_zero(pending);
        pending^=1u<<v;
        ++size;
        for(auto e:links[v]){
          if(e.to<0){
            closed=false;
          }else{
            weight+=e.length;
            unsigned bit=1u<<e.to;
            if(active&bit) pending|=bit,active^=bit;
          }
        }
      }
      if(closed){
        assert(weight%2==0);
        keep(result,size+weight/2);
      }
    }
    return result;
  }

  template<class F>
  void enumerate(F f) const {
    for(int a=0;a<period_[0];++a) for(int b=0;b<period_[1];++b)
      for(int c=0;c<period_[2];++c) for(int d=0;d<period_[3];++d) {
        Rot r{a,b,c,d};
        f(r,longest(r));
      }
  }

 private:
  struct End {int tile=-1,side=-1,length=0;};
  struct Link {int to=-1,length=0;};
  std::array<std::array<End,4>,4> end_{};
  std::array<std::array<int,4>,4> states_{};
  std::array<int,4> period_{};
  std::array<int,2> outside_{};
  int local(int v) const {
    for(int i=0;i<4;++i) if(cells[i]==v) return i;
    return -1;
  }
  static void keep(std::array<int,2>& a,int length){
    if(length>=a[0]) a[1]=a[0],a[0]=length;
    else if(length>a[1]) a[1]=length;
  }
};

struct PatchComparison {
  std::array<int,N> single, joint;
  int single_length, joint_length, patches=0;
};

inline PatchComparison compare_patches(Board& b,const std::array<int,N>& start,
                                       int length,Clock::time_point stop) {
  for(int v=0;v<N;++v) b.store(v,start[v]);
  for(int v=0;v<N;++v) b.build_links(v);
  PatchComparison ans{start,start,length,length};
  constexpr int count=(H-1)*(W-1);
  for(int i=0;i<count;++i) {
    if(Clock::now()>=stop) break;
    const int pick=(i*251+19)%count; // coprime deterministic sweep across all patches
    const int v=pick/(W-1)*W + pick%(W-1);
    ContractedPatch patch(b,v);
    patch.enumerate([&](const auto& r,const auto& cycles){
      int change=0;
      for(int k=0;k<4;++k) change+=r[k]!=start[patch.cells[k]];
      if(change==1 && cycles[0]>ans.single_length){
        ans.single=start;
        ans.single_length=cycles[0];
        for(int k=0;k<4;++k) ans.single[patch.cells[k]]=r[k];
      }
      if(cycles[0]>ans.joint_length){
        ans.joint=start;
        ans.joint_length=cycles[0];
        for(int k=0;k<4;++k) ans.joint[patch.cells[k]]=r[k];
      }
    });
    ++ans.patches;
  }
  return ans;
}

// Board graph lives on track segments. A tile with two bent segments has
// four active ports in either rotation, but couples them differently.
// Its switch can join two *different* closed cycles with exactly additive size.
struct Meter {
  int id[2*N],length[2*N],end1[2*N],end2[2*N];
  int parent[2*N],mass[2*N],head[2*N],mark[2*N];
  int next[N],root_ref[N],switches[N];
  int cnt=0, flips=0, actual=0, actual_second=0;

  void pieces(Board& b){
    std::fill_n(id,2*N,-1); cnt=0; actual=actual_second=0;
    for(int i=0;i<N;++i)for(int j=0;j<geo.size[b.orientation[i]];++j){
      int s=2*i+j;
      if(id[s]>=0) continue;
      int n=1,a=-1,z=-1;
      id[s]=cnt;
      int last=s,cur=b.edges[s][0];
      while(cur>=0 && cur!=s){
        id[cur]=cnt; ++n;
        auto ns=b.edges[cur]; int next=ns[ns[0]==last];
        last=cur; cur=next;
      }
      if(cur<0){
        a=last;last=s;cur=b.edges[s][1];
        while(cur>=0){
          id[cur]=cnt; ++n;
          auto ns=b.edges[cur]; int next=ns[ns[0]==last];
          last=cur; cur=next;
        }
        z=last;
      }else{
        if(n>=actual)actual_second=actual,actual=n;
        else actual_second=max(actual_second,n);
      }
      length[cnt]=n;end1[cnt]=a;end2[cnt]=z;++cnt;
    }
  }
  [[gnu::always_inline]] inline int find(int a){
    while(parent[a]!=a){parent[a]=parent[parent[a]];a=parent[a];}
    return a;
  }
  static double open_value(int len,int a,int z){
    a/=2; z/=2;
    return .97*len-.7*(abs(a/W-z/W)+abs(a%W-z%W));
  }
  template<bool Fuse>
  pair<double,int> evaluate(Board& b){
    pieces(b);flips=0;
    int sq=0,links=0,maxloop=actual;
    double dominant=0;
    for(int x=0;x<cnt;++x){
      int n=length[x];
      sq+=n*n;links+=n-(end1[x]>=0);
    }
    if constexpr(!Fuse) {
      dominant=1.04*actual;
      for(int x=0;x<cnt;++x)if(end1[x]>=0){
        dominant=max(dominant,open_value(length[x],end1[x],end2[x]));
      }
    } else {
      for(int x=0;x<cnt;++x){parent[x]=x;mass[x]=length[x];head[x]=-1;mark[x]=-1;}
      for(int k=0;k<b.switch_count;++k){
        const int v=b.switch_cells[k];
        int x=id[2*v],y=id[2*v+1];
        if(x==y||end1[x]>=0||end1[y]>=0)continue;
        x=find(x);y=find(y);
        if(x==y)continue;
        if(mass[x]<mass[y])swap(x,y);
        sq+=2*mass[x]*mass[y];parent[y]=x;mass[x]+=mass[y];
        maxloop=max(maxloop,mass[x]);
        switches[flips++]=v;
      }
      dominant=1.04*maxloop;
      int used=0;
      for(int k=0;k<b.switch_count;++k){
        const int v=b.switch_cells[k];
        int x=id[2*v],y=id[2*v+1];
        if((end1[x]>=0)==(end1[y]>=0))continue;
        if(end1[x]<0)swap(x,y); // x is open, y is in a closed island.
        next[used]=head[x];head[x]=used;root_ref[used++]=find(y);
      }
      // Different open paths need not realize their potential at once;
      // only the maximum of these virtual path lengths is used.
      for(int x=0;x<cnt;++x) if(end1[x]>=0){
        int n=length[x];
        for(int j=head[x];j>=0;j=next[j]){
          int r=root_ref[j];
          if(mark[r]!=x){mark[r]=x;n+=mass[r];}
        }
        dominant=max(dominant,open_value(n,end1[x],end2[x]));
      }
    }
    return {dominant+.00065*sq+.035*links,maxloop};
  }

  array<int,N> materialize(const Board& b) const{
    auto r=b.rotation;
    for(int i=0;i<flips;++i)r[switches[i]]^=1;
    return r;
  }
};

} // namespace
#ifndef AHC010_SWITCH_UNION
#define AHC010_SWITCH_UNION 1
#endif
#ifndef AHC010_LIMIT_MS
#define AHC010_LIMIT_MS 1810
#endif
struct Found {
  array<int,N> champion{}, raw{};
  int l=0, raw_l=0, flips=0, iters=0, accepted=0;
};
template<bool Fuse>
Found optimize(Board& b,Clock::time_point stop,uint32_t seed) {
  Meter meter;
  mt19937 rng(seed);
  Found best{b.rotation,b.rotation};
  double best_val=-1e100;
  auto begin=Clock::now();
  constexpr int restarts=3;
  auto record=[&](double v,int closed){
    if(meter.actual>best.raw_l){
      best.raw=b.rotation;best.raw_l=meter.actual;
    }
    if(closed>best.l || (closed==best.l && v>best_val)){
      best.l=closed;best_val=v;best.champion=meter.materialize(b);best.flips=meter.flips;
    }
  };
  for(int restart=0;restart<restarts;++restart) {
    auto stage_start=Clock::now();
    if(stage_start>=stop)break;
    auto stage_stop=begin+(stop-begin)*(restart+1)/restarts;
    for(int i=0;i<N;++i)b.store(i,rng()%b.period[i]);
    for(int i=0;i<N;++i)b.build_links(i);
    auto [current,l]=meter.evaluate<Fuse>(b);
    record(current,l);
    double temp=6.;
    for(int it=0;;++it) {
      if((it&31)==0){
        auto t=Clock::now();
        if(t>=stage_stop)break;
        double ratio=double((t-stage_start).count())/(stage_stop-stage_start).count();
        temp=6.*pow(.045,min(1.,ratio));
      }
      int u=rng()%N,v=-1,a,z=-1;
      if(rng()%100<48){
        int d=rng()%4;v=b.adj[u][d];
        if(v<0)continue;
        a=b.supports(u,d,rng);z=b.supports(v,d^2,rng);
      }else a=(b.rotation[u]+1+rng()%(b.period[u]-1))%b.period[u];
      int old_u=b.rotation[u],old_v=v<0?-1:b.rotation[v];
      if(a==old_u && (v<0||z==old_v))continue;
      b.store(u,a); if(v>=0)b.store(v,z);
      b.refresh(u); if(v>=0)b.refresh(v);
      auto [q,loop]=meter.evaluate<Fuse>(b);
      ++best.iters;
      if(q>=current || generate_canonical<double,32>(rng)<exp((q-current)/temp)){
        ++best.accepted;current=q;record(q,loop);
      }else{
        b.store(u,old_u);if(v>=0)b.store(v,old_v);
        b.refresh(u);if(v>=0)b.refresh(v);
      }
    }
  }
  return best;
}

// Actual full-board score after combining two independently feasible halves.
// A crossing-boundary cycle need not match the construction-side potential.
using Layout=array<int,N>;
array<int,2> exact_full(const array<Board,2>& b,const Layout& left,const Layout& right) {
  constexpr int C=2*W;
  array<int,H*C> tile;
  for(int i=0;i<H*C;++i){
    int r=i/C,c=i%C,h=c/W,j=r*W+c%W;
    int v=b[h].input[j],k=(h?right:left)[j];
    while(k--)v=rotate_tile[v];
    tile[i]=v;
  }
  array<unsigned char,H*C*4> seen{};
  array<int,2> lens{};
  for(int v=0;v<H*C;++v)for(int d=0;d<4;++d) {
    if(seen[4*v+d])continue;
    int u=v,j=d,n=0;
    while(u>=0 && !seen[4*u+j]){
      seen[4*u+j]=1;
      int z=to[tile[u]][j];
      if(z<0){u=-1;break;}
      int r=u/C+dr[z],c=u%C+dc[z];
      if(r<0||r>=H||c<0||c>=C){u=-1;break;}
      ++n;u=r*C+c;j=z^2;
    }
    if(u==v && j==d && n>0){
      // The other direction of each cycle is a duplicate. Consume it now.
      int u=v,j=to[tile[v]][d];
      while(!seen[4*u+j]){
        seen[4*u+j]=1;
        int z=to[tile[u]][j];
        int r=u/C+dr[z],c=u%C+dc[z];
        u=r*C+c;j=z^2;
      }
      if(n>=lens[0])lens[1]=lens[0],lens[0]=n;
      else lens[1]=max(lens[1],n);
    }
  }
  return lens;
}

#ifndef AHC010_NO_MAIN
int main() {
  using namespace std;
  const auto start=Clock::now();
  ios::sync_with_stdio(false);cin.tie(nullptr);
  array<Board,2> b;
  for(int i=0;i<H;++i){
    string row;if(!(cin>>row))return 0;
    if(row.size()!=2*W || row.find_first_not_of("01234567")!=string::npos)return 1;
    for(int j=0;j<2*W;++j)b[j/W].input[i*W+j%W]=row[j]-'0';
  }
  for(auto& z:b)z.initialize();
  constexpr bool FUSE=AHC010_SWITCH_UNION!=0;
  auto left=optimize<FUSE>(b[0],start+chrono::milliseconds(AHC010_LIMIT_MS/2),1739);
  auto right=optimize<FUSE>(b[1],start+chrono::milliseconds(AHC010_LIMIT_MS),7181);
  auto pa=compare_patches(b[0],left.champion,left.l,start+chrono::milliseconds(AHC010_LIMIT_MS+50));
  auto pb=compare_patches(b[1],right.champion,right.l,start+chrono::milliseconds(AHC010_LIMIT_MS+100));
  array<const Layout*,3> la{&pa.joint,&left.champion,&left.raw},ra{&pb.joint,&right.champion,&right.raw};
  int ans=-1,ai=0,bi=0;
  array<int,2> lens{};
  for(int i=0;i<3;++i)for(int j=0;j<3;++j){
    auto q=exact_full(b,*la[i],*ra[j]);
    if(q[0]*q[1]>ans){
      ans=q[0]*q[1];ai=i;bi=j;lens=q;
    }
  }
  auto output=[&](ostream& out,const Layout& a,const Layout& b){
    for(int i=0;i<H;++i)for(const auto& p:{cref(a),cref(b)})
      for(int j=0;j<W;++j)out<<char('0'+p.get()[i*W+j]);
    out<<'\n';
  };
  output(cout,*la[ai],*ra[bi]);
  cerr<<"{\"fuse\":"<<FUSE<<",\"score\":"<<ans<<",\"L1\":"<<lens[0]<<",\"L2\":"<<lens[1]
      <<",\"left\":"<<left.l<<",\"right\":"<<right.l<<",\"raw_left\":"<<left.raw_l<<",\"raw_right\":"<<right.raw_l
      <<",\"best_flips_left\":"<<left.flips<<",\"best_flips_right\":"<<right.flips
      <<",\"iters_left\":"<<left.iters<<",\"iters_right\":"<<right.iters
      <<",\"accepted_left\":"<<left.accepted<<",\"accepted_right\":"<<right.accepted
      <<",\"patches_left\":"<<pa.patches<<",\"patches_right\":"<<pb.patches
      <<",\"patch_left\":"<<pa.joint_length<<",\"patch_right\":"<<pb.joint_length
      <<",\"pick_left\":"<<ai<<",\"pick_right\":"<<bi<<"}\n";
}
#endif
