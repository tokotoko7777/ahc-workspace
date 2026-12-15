#pragma GCC optimize("O3")
#include <bits/stdc++.h>
// MIT, packed-line shifts: https://github.com/tokotoko7777/ahc-workspace/blob/98a9e65e998f57a10a8f0b3f2cf2514a0b73b4cf/library/packed-line-shift.hpp
#include <array>
#include <cassert>
#include <cstdint>

// Small board packed as one uint32_t per row. Bits outside N are zero.
template<int N>
struct PackedLineShift {
  static_assert(1<=N && N<=32);
  using Board=std::array<std::uint32_t,N>;
  static constexpr std::uint32_t mask=std::uint32_t(-1)>>(32-N);

  static std::uint32_t get(const Board& rows,bool column,int index){
    assert(0<=index&&index<N);
    if(!column)return rows[index];
    std::uint32_t bits=0;
    for(int i=0;i<N;++i)bits|=((rows[i]>>index)&1u)<<i;
    return bits;
  }
  static void put(Board& rows,bool column,int index,std::uint32_t bits){
    assert(0<=index&&index<N);
    bits&=mask;
    if(!column){rows[index]=bits;return;}
    for(int i=0;i<N;++i)
      rows[i]=(rows[i]&~(1u<<index))|(((bits>>i)&1u)<<index);
  }
  static std::uint32_t shifted(std::uint32_t bits,int distance,bool positive){
    assert(distance>=0);
    if(distance>=N)return 0;
    return positive?(bits<<distance)&mask:(bits&mask)>>distance;
  }
};

using namespace std;
#ifndef AHC042_PREP
#define AHC042_PREP 0
#endif
#ifndef AHC042_WIDTH
#define AHC042_WIDTH 22
#endif
#ifndef AHC042_BEAM
#define AHC042_BEAM 1
#endif
namespace {
using Clock=chrono::steady_clock;
constexpr int N=20,ONI=40;
using Packed=PackedLineShift<N>;
struct Board {
  array<uint32_t,N> x{},o{};
  bool operator==(const Board&)const=default;
};
struct Macro{
  uint8_t axis=0,sign=0,line=0,out=0,back=0;
};
using Plan=vector<Macro>;
struct Choice{Macro prep{},eject{};};
Board apply(const Board& b,Macro m){
  Board c=b;
  auto f=[&](auto& rows){
    uint32_t initial=Packed::get(rows,m.axis,m.line),out=Packed::shifted(initial,m.out,m.sign);
    Packed::put(rows,m.axis,m.line,Packed::shifted(out,m.back,!m.sign));
  };
  f(c.x);f(c.o);
  return c;
}
template<class Visit>
void moves(const Board& b,bool partial,Visit visit){
  for(int axis=0;axis<2;++axis)for(int i=0;i<N;++i){
    uint32_t x=Packed::get(b.x,axis,i),o=Packed::get(b.o,axis,i);
    if(!x)continue;
    for(int positive=0;positive<2;++positive){
      int maxd=o==0?N:positive?N-int(bit_width(o)):int(countr_zero(o));
      int removed=0;
      for(int d=1;d<=maxd;++d){
        int bit=positive?N-d:d-1;
        if(!(x>>bit&1u))continue;
        ++removed;
        Macro m{uint8_t(axis),uint8_t(positive),uint8_t(i),uint8_t(d),uint8_t(d)};
        visit(m,removed);
        if(partial){
          m.back=0;visit(m,removed);
          if(d>1){m.back=d/2;visit(m,removed);}
        }
      }
    }
  }
}
template<class Visit>
void preps(const Board& b,Visit visit){
  int count=0;
  for(int axis=0;axis<2;++axis)for(int i=0;i<N;++i){
    uint32_t x=Packed::get(b.x,axis,i),o=Packed::get(b.o,axis,i);
    for(int sign=0;sign<2;++sign)for(int d=2;d<=7;++d){
      const int k=sign?N-d:d-1;
      if(!(x>>k&1u))continue;
      const uint32_t removed=sign?Packed::mask^((1u<<k)-1u):(1u<<(k+1))-1u;
      const uint32_t blockers=o&removed;
      if(popcount(blockers)!=1)continue;
      const int line_id=countr_zero(blockers);
      for(int t=0;t<2;++t){
        uint32_t at_exit=1u<<(t?N-1:0);
        if((Packed::get(b.x,!axis,line_id)|Packed::get(b.o,!axis,line_id))&at_exit)continue;
        const Macro prep{uint8_t(!axis),uint8_t(t),uint8_t(line_id),1,0};
        auto p=apply(b,prep);
        uint32_t newo=Packed::get(p.o,axis,i),newx=Packed::get(p.x,axis,i);
        if(newo&removed || !(newx&removed))continue;
        const int kills=popcount(newx&removed);
        for(int back:{0,d/2,d}){
          const Macro eject{uint8_t(axis),uint8_t(sign),uint8_t(i),uint8_t(d),uint8_t(back)};
          visit(Choice{prep,eject},kills,apply(p,eject));
        }
        if(++count>=16)return;
      }
    }
  }
}
int projection(const Board& b){
  array<int,N> col_min,col_max;
  for(int j=0;j<N;++j){
    uint32_t o=Packed::get(b.o,1,j);
    col_min[j]=o?countr_zero(o):N;
    col_max[j]=int(bit_width(o))-1;
  }
  int sum=0;
  for(int i=0;i<N;++i){
    uint32_t o=b.o[i];
    int l=o?countr_zero(o):N,r=int(bit_width(o))-1;
    for(uint32_t s=b.x[i];s;s&=s-1){
      int j=countr_zero(s);
      int best=N+1;
      if(j<l)best=min(best,j+1);
      if(j>r)best=min(best,N-j);
      if(i<col_min[j])best=min(best,i+1);
      if(i>col_max[j])best=min(best,N-i);
      if(best>N)return -1;
      sum+=best;
    }
  }
  return sum;
}
Plan greedy(Board b,int remain=ONI){
  Plan out;
  while(remain){
    Macro next{};int covered=0;
    moves(b,false,[&](Macro m,int k){
      if(!covered||m.out*covered<next.out*k||(m.out*covered==next.out*k&&m.out<next.out)){
        next=m;covered=k;
      }
    });
    assert(covered>0);
    b=apply(b,next);out.push_back(next);remain-=covered;
  }
  return out;
}
int total(const Plan& p){int s=0;for(auto m:p)s+=m.out+m.back;return s;}
Plan beam(const Board& board,Plan best,Clock::time_point deadline,int& checks){
  struct State{Board board;array<Choice,ONI> seq;int length=0,spent=0,rank=0;};
  array<vector<State>,ONI+1> bucket;
  bucket[ONI].push_back({board,{}});
  int limit=total(best);
  constexpr int Width=AHC042_WIDTH;
  auto ranked=[](const State& a,const State& b){return pair{a.rank,a.spent}<pair{b.rank,b.spent};};
  for(int remain=ONI;remain>0;--remain){
    auto& vec=bucket[remain];
    sort(vec.begin(),vec.end(),ranked);
    vector<const State*> used;
    for(const auto& state:vec){
      if(Clock::now()>=deadline)return best;
      if(int(used.size())>=Width)break;
      if(any_of(used.begin(),used.end(),[&](auto q){return q->board==state.board;}))continue;
      used.push_back(&state);
      auto enter=[&](Choice m,int removed,const Board& next){
        const int cost=state.spent+m.prep.out+m.eject.out+m.eject.back,left=remain-removed;
        ++checks;
        if(cost>=limit)return;
        if(!left){
          auto append=[&](Choice c){if(c.prep.out)best.push_back(c.prep);best.push_back(c.eject);};
          limit=cost;best.clear();
          for(int i=0;i<state.length;++i)append(state.seq[i]);
          append(m);return;
        }
        int p=projection(next);
        if(p<0)return; // Keep a certified restore-only completion.
        State q{next,state.seq,state.length+1,cost,8*cost+9*p};
        q.seq[state.length]=m;
        auto& v=bucket[left];
        v.push_back(q);
        if(v.size()>=24*Width){
          nth_element(v.begin(),v.begin()+12*Width,v.end(),ranked);
          v.resize(12*Width);
        }
      };
      moves(state.board,true,[&](Macro m,int removed){enter(Choice{{},m},removed,apply(state.board,m));});
      if(AHC042_PREP)preps(state.board,enter);
    }
    vector<State>().swap(vec);
  }
  return best;
}
// Exact only for stationary ejection-and-return moves, optionally followed by
// one non-returning ray. Neither value is a lower bound for the full game.
struct CoverChoice {
  Macro move;
  unsigned mask;
};
struct Catalog {
  int k=0;
  vector<CoverChoice> opts,raw;
  array<int,12> row{},col{};
  static unsigned piece_count(const Board& b){
    unsigned k=0;for(auto r:b.x)k+=popcount(r);return k;
  }
  Catalog(const Board& b){
    array<array<int,N>,N> id{};
    for(int r=0;r<N;r++)for(uint32_t s=b.x[r];s;s&=s-1){
      int c=countr_zero(s);
      id[r][c]=k;
      assert(k<12);
      row[k]=r;col[k]=c;++k;
    }
    assert(k<=12);
    vector<CoverChoice> options;
    for(int axis=0;axis<2;axis++)for(int j=0;j<N;j++){
      const uint32_t x=Packed::get(b.x,axis,j),o=Packed::get(b.o,axis,j);
      if(!x)continue;
      for(int sign=0;sign<2;sign++){
        const int maxd=o?(sign?N-int(bit_width(o)):countr_zero(o)):N;
        unsigned mask=0;
        for(int d=1;d<=maxd;d++){
          const int i=sign?N-d:d-1;
          if(x>>i&1u){
            const int v=axis?id[i][j]:id[j][i];
            mask|=1u<<v;
            options.push_back({Macro{uint8_t(axis),uint8_t(sign),uint8_t(j),uint8_t(d),uint8_t(d)},mask});
          }
        }
      }
    }
    raw=options;
    for(int i=0;i<(int)options.size();i++){
      const auto a=options[i];
      bool dominated=false;
      for(int j=0;j<(int)options.size();j++)if(i!=j){
        const auto b=options[j];
        if((a.mask&~b.mask)==0 && (b.move.out<a.move.out ||
          (b.move.out==a.move.out && (a.mask!=b.mask || j<i)))){
          dominated=true;break;
        }
      }
      if(!dominated)opts.push_back(a);
    }
  }
};
constexpr int INF_COVER=30000;
struct CoverAnswer {
  Plan full,last,parallel;
  int fullCost=0,lastCost=0,parallelCost=0;
  int states=0;
};
struct ExactCover {
  const Catalog& cat;
  vector<int16_t> memo;
  vector<uint8_t> parent;
  array<vector<int>,12> by;
  int states=0;
  ExactCover(const Catalog& c):cat(c),memo(1<<c.k,-1),parent(1<<c.k){
    memo[0]=0;
    for(int i=0;i<(int)c.opts.size();i++){
      for(unsigned m=c.opts[i].mask;m;m&=m-1)by[countr_zero(m)].push_back(i);
    }
  }
  int solve(unsigned mask){
    if(memo[mask]>=0)return memo[mask];
    ++states;
    int pivot=countr_zero(mask);
    for(unsigned m=mask&(mask-1);m;m&=m-1){
      const int j=countr_zero(m);
      if(by[j].size()<by[pivot].size())pivot=j;
    }
    int best=INF_COVER;
    int id=0;
    for(int i:by[pivot]){
      const auto& opt=cat.opts[i];
      const int v=2*opt.move.out+solve(mask&~opt.mask);
      if(v<best){best=v;id=i;}
    }
    parent[mask]=id;
    return memo[mask]=best;
  }
  Plan materialize(unsigned mask)const{
    Plan p;
    while(mask){
      assert(memo[mask]<INF_COVER && memo[mask]>=0);
      const auto& opt=cat.opts[parent[mask]];
      p.push_back(opt.move);
      mask&=~opt.mask;
    }
    return p;
  }
  pair<int,Plan> parallel_end(int bound){
    const unsigned all=(1u<<cat.k)-1;
    unsigned bestMask=0;
    int bestAxis=-1;
    auto make_options=[&](int axis){
      array<vector<int>,N> options;
      for(int i=0;i<(int)cat.raw.size();i++){
        auto m=cat.raw[i].move;
        if(m.axis==axis)options[m.line].push_back(i);
      }
      return options;
    };
    auto cheapest=[&](const vector<int>& options,unsigned need){
      int best=-1;
      for(int i:options)if((need&~cat.raw[i].mask)==0
          &&(best<0||cat.raw[i].move.out<cat.raw[best].move.out))best=i;
      return best;
    };
    for(int axis=0;axis<2;axis++){
      const auto& ids=axis?cat.col:cat.row;
      const auto options=make_options(axis);
      array<unsigned,N> line{};
      for(int i=0;i<cat.k;i++)line[ids[i]]|=1u<<i;
      vector<int16_t> price(all+1,INF_COVER),cost(all+1,INF_COVER);
      cost[0]=0;
      for(int a=0;a<N;a++)for(unsigned sub=line[a];sub;sub=line[a]&(sub-1)){
        const int best=cheapest(options[a],sub);
        if(best>=0)price[sub]=cat.raw[best].move.out;
      }
      for(unsigned mask=1;mask<=all;mask++){
        const unsigned part=mask&line[ids[countr_zero(mask)]];
        const int z=cost[mask^part]+price[part];
        if(z<INF_COVER)cost[mask]=z;
        if(z>=bound)continue;
        const int value=z+solve(all&~mask);
        if(value<bound){bound=value;bestAxis=axis;bestMask=mask;}
      }
    }
    if(bestAxis<0)return {bound,materialize(all)};
    Plan result=materialize(all&~bestMask);
    const auto options=make_options(bestAxis);
    const auto& ids=bestAxis?cat.col:cat.row;
    array<unsigned,N> need{};
    for(unsigned m=bestMask;m;m&=m-1){
      int i=countr_zero(m);need[ids[i]]|=1u<<i;
    }
    for(int j=0;j<N;j++)if(need[j]){
      const int k=cheapest(options[j],need[j]);
      assert(k>=0);
      Macro m=cat.raw[k].move;m.back=0;result.push_back(m);
    }
    return {bound,move(result)};
  }
  CoverAnswer both(bool use_last,bool use_parallel=false){
    const unsigned all=(1u<<cat.k)-1;
    const int score=solve(all);
    CoverAnswer answer;
    answer.fullCost=answer.lastCost=answer.parallelCost=score;
    if(score>=INF_COVER){answer.states=states;return answer;}
    answer.full=materialize(all);
    if(use_last){
      int last=-1;
      // All previous options restore positions. The final option is outgoing
      // only, and may overlap earlier removals without affecting feasibility.
      for(int i=0;i<(int)cat.opts.size();i++){
        const auto& q=cat.opts[i];
        const int cost=q.move.out+solve(all&~q.mask);
        if(cost<answer.lastCost){last=i;answer.lastCost=cost;}
      }
      if(last>=0){
        const auto& q=cat.opts[last];
        answer.last=materialize(all&~q.mask);
        Macro z=q.move;z.back=0;
        answer.last.push_back(z);
      }else answer.last=answer.full;
    }
    if(use_parallel){
      auto [cost,plan]=parallel_end(score);
      answer.parallelCost=cost;
      answer.parallel=move(plan);
    }
    answer.states=states;
    return answer;
  }
};
struct BoardHash {
  size_t operator()(const Board& b)const{
    uint64_t h=1469598103934665603ULL;
    for(int i=0;i<N;i++){
      h^=(uint64_t(b.x[i])<<21)|b.o[i];h*=1099511628211ULL;
    }
    return h;
  }
};
struct TailLog {
  long long offers=0,states=0,cache_hits=0,improved=0,improve_steps=0;
  long long work=0;
  int passes=0,finished_passes=0,first_turns=0;
  unordered_map<Board,CoverAnswer,BoardHash> cache;
};

Plan portfolio_pass(const Board& board,Plan best,Clock::time_point deadline,
                    int width,bool prep,int mode,TailLog& stat,
                    bool audit=false,bool* finished=nullptr) {
  struct State{Board board;array<Choice,ONI> seq;int length=0,spent=0,rank=0;};
  array<vector<State>,ONI+1> bucket;
  bucket[ONI].push_back({board,{}});
  int limit=total(best);
  const int Width=width;
  auto ranked=[](const State& a,const State& b){return pair{a.rank,a.spent}<pair{b.rank,b.spent};};
  auto prefix=[&](const State& state){
    Plan ans;
    ans.reserve(2*state.length+12);
    for(int i=0;i<state.length;i++){
      const auto c=state.seq[i];
      if(c.prep.out)ans.push_back(c.prep);
      ans.push_back(c.eject);
    }
    return ans;
  };
  for(int remain=ONI;remain>0;--remain){
    auto& vec=bucket[remain];
    sort(vec.begin(),vec.end(),ranked);
    vector<const State*> used;
    for(const auto& state:vec){
      if(Clock::now()>=deadline)return best;
      if(int(used.size())>=Width)break;
      if(any_of(used.begin(),used.end(),[&](auto q){return q->board==state.board;}))continue;
      used.push_back(&state);
      if(remain<=12&&int(used.size())<=(audit?8:4)&&((mode>0&&state.spent<limit)||audit)){
        ++stat.offers;
        auto f=stat.cache.find(state.board);
        if(f==stat.cache.end()){
          const Catalog catalog(state.board);
          assert(catalog.k==remain);
          CoverAnswer result=ExactCover(catalog).both(mode==2||audit,mode==4||audit);
          stat.states+=result.states;
          f=stat.cache.emplace(state.board,move(result)).first;
        }else ++stat.cache_hits;
        const auto& r=f->second;
        if(audit){
          assert(r.fullCost<INF_COVER);
          const auto gr=total(greedy(state.board,remain));
          cerr<<"snapshot "<<remain<<' '<<int(used.size())<<' '<<state.spent<<' '
            <<gr<<' '<<r.fullCost<<' '<<r.lastCost<<' '<<r.parallelCost<<' '<<limit<<' '<<BoardHash{}(state.board)<<'\n';
        }
        if(mode>0){
          const int finish=mode==1?r.fullCost:mode==2?r.lastCost:r.parallelCost;
          const Plan& tail=mode==1?r.full:mode==2?r.last:r.parallel;
          if(state.spent+finish<limit){
            stat.improve_steps+=limit-state.spent-finish;
            ++stat.improved;
            limit=state.spent+finish;
            best=prefix(state);
            best.insert(best.end(),tail.begin(),tail.end());
          }
        }
      }
      auto enter=[&](Choice m,int removed,const Board& next){
        const int cost=state.spent+m.prep.out+m.eject.out+m.eject.back,left=remain-removed;
        ++stat.work;
        // Only spent moves against an actual complete incumbent may prune.
        // An exact return-only tail cost never rejects a different continuation.
        if(cost>=limit)return;
        if(!left){
          limit=cost;best=prefix(state);
          if(m.prep.out)best.push_back(m.prep);best.push_back(m.eject);
          return;
        }
        int p=projection(next);
        if(p<0)return; // Same certified solvability condition as the old beam.
        State q{next,state.seq,state.length+1,cost,8*cost+9*p};
        q.seq[state.length]=m;
        auto& v=bucket[left];
        v.push_back(q);
        if(v.size()>=24*Width){
          nth_element(v.begin(),v.begin()+12*Width,v.end(),ranked);
          v.resize(12*Width);
        }
      };
      moves(state.board,true,[&](Macro m,int removed){enter(Choice{{},m},removed,apply(state.board,m));});
      if(prep)preps(state.board,enter);
    }
    vector<State>().swap(vec);
  }
  if(finished)*finished=true;
  return best;
}
Plan portfolio(const Board& b, Plan ans, Clock::time_point end, int mode,TailLog& stat){
  // Shared safeguard: a complete old preparation beam before any tail use.
  bool complete=false;
  ans=portfolio_pass(b,move(ans),end,22,true,0,stat,false,&complete);
  ++stat.passes;stat.finished_passes+=complete;
  stat.first_turns=total(ans);
  int pass=0;
  // Same ordered widening schedule and bound for every experimental arm.
  while(Clock::now()<end){
    const int width=min(152,30+8*pass);
    const bool prep=pass%3!=0;
    complete=false;
    ans=portfolio_pass(b,move(ans),end,width,prep,mode,stat,false,&complete);
    ++stat.passes;stat.finished_passes+=complete;
    ++pass;
    if(pass>=19)break;
  }
  return ans;
}
}
#ifndef AHC042_TEST
#ifndef AHC042_TIME
#define AHC042_TIME 1350
#endif
#ifndef AHC042_MODE
#define AHC042_MODE 2
#endif
#ifndef AHC042_TRACE
#define AHC042_TRACE 0
#endif
int main(){
  const auto deadline=Clock::now()+chrono::milliseconds(AHC042_TIME);
  ios::sync_with_stdio(false);cin.tie(nullptr);
  int n;if(!(cin>>n))return 0;
  assert(n==N);
  Board b;
  for(int r=0;r<N;++r){
    string s;cin>>s;
    for(int c=0;c<N;++c){
      if(s[c]=='x')b.x[r]|=1u<<c;
      if(s[c]=='o')b.o[r]|=1u<<c;
    }
  }
  auto plan=greedy(b);int base=total(plan);
  TailLog stat;
  if(AHC042_MODE==3){
    plan=portfolio_pass(b,move(plan),deadline,22,true,0,stat,true);
    stat.first_turns=total(plan);
  }else plan=portfolio(b,move(plan),deadline,AHC042_MODE,stat);
  if(AHC042_TRACE){
    cerr<<"base="<<base<<" turns="<<total(plan)<<" checks="<<stat.work<<'\n';
    cerr<<"tail "<<stat.first_turns<<' '<<stat.passes<<' '<<stat.finished_passes<<' '
        <<stat.offers<<' '<<stat.cache_hits<<' '<<stat.states<<' '<<stat.improved<<' '<<stat.improve_steps<<'\n';
  }
  for(auto m:plan){
    for(int k=0;k<m.out;++k)cout<<(m.axis?(m.sign?'D':'U'):(m.sign?'R':'L'))<<' '<<int(m.line)<<'\n';
    for(int k=0;k<m.back;++k)cout<<(m.axis?(m.sign?'U':'D'):(m.sign?'L':'R'))<<' '<<int(m.line)<<'\n';
  }
}
#endif
