#pragma GCC optimize("O3")
// AHC015 / Halloween Candy.
// Paired rollout baseline: https://github.com/tokotoko7777/ahc-workspace/commit/3cbfb52d69faa1f03318633c1289710bbb7b4ec4
// Board/flood routines adapted from that repository (see LICENSE).
#include <algorithm>
#include <cassert>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <utility>
using namespace std;
#ifndef AHC015_USE_JOIN
#define AHC015_USE_JOIN 1
#endif
#ifndef AHC015_SAMPLES
#define AHC015_SAMPLES 26
#endif
#ifndef AHC015_SALT
#define AHC015_SALT 150091ULL
#endif
namespace {
using Clock=chrono::steady_clock;
using TP=Clock::time_point;
using Mask=__uint128_t;
constexpr int N=10,T=100,W=11,END=99;
struct Board {uint8_t a[T]{};};
struct Flavors {int f[T];};
struct Routes {int a[4][N][N];};
constexpr Routes lane=[] {
  Routes r{};
  for(int j=0;j<N;++j)for(int k=0;k<N;++k) {
    r.a[0][j][k]=k*N+j;
    r.a[1][j][k]=(N-1-k)*N+j;
    r.a[2][j][k]=j*N+k;
    r.a[3][j][k]=j*N+N-1-k;
  }
  return r;
}();
struct GridMask {Mask a[T];Mask all,top,bottom,left,right;};
constexpr GridMask cells=[] {
  GridMask g{};
  for(int r=0;r<N;++r)for(int c=0;c<N;++c) {
    const Mask m=Mask(1)<<(r*W+c);
    g.a[r*N+c]=m;g.all|=m;
    if(!r)g.top|=m;
    if(r==N-1)g.bottom|=m;
    if(!c)g.left|=m;
    if(c==N-1)g.right|=m;
  }
  return g;
}();
int pop(Mask m){return __builtin_popcountll(uint64_t(m))+__builtin_popcountll(uint64_t(m>>64));}
int index_of(Mask m){
  uint64_t lo=uint64_t(m);
  return lo?__builtin_ctzll(lo):64+__builtin_ctzll(uint64_t(m>>64));
}
Mask around(Mask a){return ((a<<1)|(a>>1)|(a<<W)|(a>>W))&cells.all;}
template<class Visit> inline void components(Mask remaining,Visit v){
  while(remaining) {
    Mask group=remaining&(-remaining),front=group;
    remaining^=group;
    while(front) {
      front=around(front)&remaining;
      remaining^=front;group|=front;
    }
    v(group,pop(group));
  }
}
struct ColorMasks {Mask of[4];};
ColorMasks encode(const Board& b) {
  ColorMasks m{};
  for(int i=0;i<T;++i)m.of[b.a[i]]|=cells.a[i];
  return m;
}
Board tilt(const Board& b,int d) {
  Board a;
  for(int r=0;r<N;++r) {
    const int* p=lane.a[d][r];
    int j=0;
    for(int k=0;k<N;++k) {
      const auto v=b.a[p[k]];
      if(v)a.a[p[j++]]=v;
    }
  }
  return a;
}
void place(Board& b,int rank,int color){
  for(int i=0;i<T;++i)if(!b.a[i]&&--rank==0){b.a[i]=uint8_t(color);return;}
  assert(false);
}
int raw_value(const ColorMasks& mask,int time) {
  int square=0,pairs=0;
  for(int c=1;c<=3;++c){
    auto m=mask.of[c];
    components(m,[&](Mask,int size){square+=size*size;});
    if(time<END){
      pairs+=pop(m&(m<<1));
      pairs+=pop(m&(m<<W));
    }
  }
  return square+(time<55?5:time<88?3:time<END?1:0)*pairs;
}
int raw_value(const Board& b,int time){return raw_value(encode(b),time);}
struct Landing {
  Mask row,col; // if a stable tilt reads the occupied order from this row or column
};
Landing stable_landings(Mask empty){
  const Mask occupied=cells.all^empty;
  Landing l{};
  // If a non-border occupied cell lacks the neighboring occupied cell closer
  // to that border, the tilt would move an old candy and is not admissible.
  if(!(occupied&~cells.top&~(occupied<<W)))l.col|=(cells.top|(occupied<<W))&empty;
  if(!(occupied&~cells.bottom&~(occupied>>W)))l.col|=(cells.bottom|(occupied>>W))&empty;
  if(!(occupied&~cells.left&~(occupied<<1)))l.row|=(cells.left|(occupied<<1))&empty;
  if(!(occupied&~cells.right&~(occupied>>1)))l.row|=(cells.right|(occupied>>1))&empty;
  return l;
}
// Sum of the exact pure merger gains, once for each uniformly likely empty rank.
// Existing pieces stay put in at least one tested tilt. An ordinary join of the
// new one onto a single component scores no bonus here; raw_value covers size.
int stable_merge_sum(const ColorMasks& m,int next_color) {
  const Mask empty=m.of[0],flavor=m.of[next_color];
  if(!empty||!flavor||(flavor&(flavor-1))==0)return 0;
  const auto landing=stable_landings(empty);
  const Mask target=landing.row|landing.col;
  if(!target||(around(flavor)&target)==0)return 0;
  int previous[N*W]{},gain[N*W]{};
  bool useful=false;
  components(flavor,[&](Mask region,int size){
    Mask gateways=around(region)&target;
    while(gateways) {
      int a=index_of(gateways);
      gateways&=gateways-1;
      const int extra=2*previous[a]*size; // each pair of distinct incident components once
      useful|=extra>0;
      gain[a]+=extra;
      previous[a]+=size;
    }
  });
  if(!useful)return 0;
  int row[N]{},col[N]{};
  for(Mask g=landing.row;g;g&=g-1){
    const int p=index_of(g);row[p/W]=max(row[p/W],gain[p]);
  }
  for(Mask g=landing.col;g;g&=g-1){
    const int p=index_of(g);col[p%W]=max(col[p%W],gain[p]);
  }
  // Before the next tilt, the solver sees q. It can take the better of a
  // row-stable or a column-stable placement; never add mutually exclusive moves.
  int result=0;
  for(Mask e=empty;e;e&=e-1){const int q=index_of(e);result+=max(row[q/W],col[q%W]);}
  return result;
}
struct Stats {
  int sampled=0,placements=0,greedy=0,active=0,changed=0,partial=0,guard=0;
  int64_t boost_if_chosen=0;
};
struct Greedy {Board b;int base;};
Greedy greedy(const Board& b,int t,int next,Stats& stat) {
  Greedy answer{{},-1};
  int best=-1,old=-1,which=-1,plain=-1,winning_boost=0;
  bool positive=false;
  const int denom=t<END?END-t:1;
  for(int d=0;d<4;++d){
    Board child=tilt(b,d);
    auto masks=encode(child);
    const int raw=raw_value(masks,t);
    int boost=0;
#if AHC015_USE_JOIN
    if(next)boost=stable_merge_sum(masks,next);
#endif
    const int key=raw*denom+boost;
    if(raw>old){old=raw;plain=d;}
    if(key>best){best=key;which=d;answer={child,raw};winning_boost=boost;}
    positive|=boost>0;
  }
#ifdef AHC015_DIAG
  ++stat.greedy;stat.active+=positive;stat.changed+=which!=plain;
  stat.boost_if_chosen+=winning_boost;
#else
  (void)stat;(void)which;(void)plain;(void)winning_boost;(void)positive;
#endif
  return answer;
}
int exact_after(const Board& placed,int t,const Flavors& color){
  if(t==END)return raw_value(placed,t);
  int best=0;
  for(int d=0;d<4;++d) {
    auto child=tilt(placed,d);
    int score=0;
    for(int rank=1;rank<T-t;++rank){
      auto copy=child;place(copy,rank,color.f[t+1]);
      score+=exact_after(copy,t+1,color);
    }
    best=max(best,score);
  }
  return best;
}
struct Rng {
  uint64_t x=AHC015_SALT;
  unsigned next(){x^=x<<13;x^=x>>7;x^=x<<17;return x>>19;}
  int rank(int size){return 1+((uint64_t(next())*size)>>32);}
};
int decision(const Board& b,int t,const Flavors& color,Rng& rng,TP hard,Stats& stat) {
  Board a[4];int q[4];
  int64_t score[4]{};
  for(int d=0;d<4;++d){a[d]=tilt(b,d);q[d]=raw_value(a[d],t);}
  if(t==END)return 0;
  if(Clock::now()>=hard){
    ++stat.guard;
    return int(max_element(q,q+4)-q);
  }
  if(t>=T-4){
    for(int d=0;d<4;++d)for(int rank=1;rank<T-t;++rank){
      auto child=a[d];place(child,rank,color.f[t+1]);
      score[d]+=exact_after(child,t+1,color);
    }
  }else{
    const auto stop=min(hard,Clock::now()+chrono::milliseconds(15));
    const int h=min(6,END-t);
    int sample=0;
    for(;sample<AHC015_SAMPLES && Clock::now()<stop;++sample){
      int ranks[6];
      for(int i=0;i<h;++i)ranks[i]=rng.rank(END-t-i);
      for(int d=0;d<4;++d){
        auto child=a[d];
        int leaf=q[d],sum=0;
        for(int i=0;i<h;++i){
          const int now=t+i+1;
          place(child,ranks[i],color.f[now]);
          auto pick=greedy(child,now,now<END?color.f[now+1]:0,stat);
          child=pick.b;leaf=pick.base;sum+=leaf;
        }
        score[d]+=int64_t(leaf)*h*5+sum;
      }
    }
    stat.sampled+=sample;stat.placements+=sample*h*4;stat.partial+=sample<AHC015_SAMPLES;
  }
  int which=0;
  for(int d=1;d<4;++d)
    if(score[d]>score[which]||(score[d]==score[which]&&q[d]>q[which]))which=d;
  return which;
}
} // namespace
#ifndef AHC015_NO_MAIN
int main(){
  const auto begin=Clock::now();
  ios::sync_with_stdio(false);cin.tie(nullptr);
  Flavors flavor;
  for(int i=0;i<T;++i)if(!(cin>>flavor.f[i]))return 0;
  Board state;
  Rng rng;
  Stats stat;
  const auto hard=begin+chrono::milliseconds(1790);
  for(int t=0;t<T;++t) {
    int rank;if(!(cin>>rank))return 0;
    place(state,rank,flavor.f[t]);
    const int d=decision(state,t,flavor,rng,hard,stat);
    state=tilt(state,d);
    cout.put("FBLR"[d]);cout.put('\n');cout.flush();
  }
#ifdef AHC015_DIAG
  cerr<<"raw="<<raw_value(state,END)<<" sampled="<<stat.sampled<<" placements="<<stat.placements
      <<" greedy="<<stat.greedy<<" active="<<stat.active<<" changed="<<stat.changed
      <<" boost="<<stat.boost_if_chosen<<" partial="<<stat.partial<<" guard="<<stat.guard<<'\n';
#endif
}
#endif

