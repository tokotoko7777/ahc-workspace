#pragma GCC optimize("O3")
// Own frozen two-anchor baseline: https://github.com/tokotoko7777/ahc-workspace/blob/508d161add61b6185f17ab86fd2ce819d164009c/problems/ahc049/main.cpp
#include <bits/stdc++.h>
// Source: https://github.com/tokotoko7777/ahc-workspace/blob/508d161add61b6185f17ab86fd2ce819d164009c/library/stack-durability-reserve.hpp
#include <array>
#include <cassert>

// Reserve of each stack layer after returning directly home. Extending
// by a new top item changes earlier reserves by detour*old_upper_load
// plus new_item_weight*new_distance_home. All accepted margins strictly
// positive, which certifies the partial trip can then finish safely.
template<int Capacity>
struct StackDurabilityReserve {
  struct Entry{long long margin=0,above=0;};
  std::array<Entry,Capacity> layer{};
  int size=0,home=0;

  bool append(long long weight,long long durability,int path,int next_home){
    assert(weight>=0&&durability>0&&path>=0&&next_home>=0);
    const long long delta=static_cast<long long>(path)+next_home-home;
    assert(delta>=0);
    if(size>=Capacity)return false;
    for(int i=0;i<size;++i)
      if(layer[i].margin<=layer[i].above*delta+weight*next_home)return false;
    for(int i=0;i<size;++i){
      layer[i].margin-=layer[i].above*delta+weight*next_home;
      layer[i].above+=weight;
    }
    layer[size++]={durability,0};
    home=next_home;
    return true;
  }
};
using namespace std;
#ifndef AHC049_BEAM
#define AHC049_BEAM 1
#endif
#ifndef AHC049_ANCHORS
#define AHC049_ANCHORS 1
#endif
namespace {
using Clock=chrono::steady_clock;
constexpr int N=20,V=N*N,MAX_BOX=14;
using Reserve=StackDurabilityReserve<MAX_BOX>;
struct Tour{
  Reserve reserve;
  array<int,MAX_BOX> box{};
  int size=0,detour=0,saving=0;
  int at()const{return box[size-1];}
};
struct Problem{
  mutable long long probes=0;
  array<int,V> weight,dur;
  array<array<uint8_t,V>,V> distance;
  array<vector<int>,V> near;
  static int home(int p){return p/N+p%N;}
  void read(){
    int n;cin>>n;assert(n==N);
    for(int& x:weight)cin>>x;
    for(int& x:dur)cin>>x;
    for(int p=0;p<V;++p)for(int q=1;q<V;++q){
      int d=abs(p/N-q/N)+abs(p%N-q%N);
      distance[p][q]=d;
      if(d>0&&d<=8)near[p].push_back(q);
    }
  }
  Tour first(int p)const{
    Tour t;
    bool ok=t.reserve.append(weight[p],dur[p],home(p),home(p));
    assert(ok);t.box[0]=p;t.size=1;
    return t;
  }
  bool append(Tour& t,int p,int detour_cap)const{
    if(t.size>=MAX_BOX||find(t.box.begin(),t.box.begin()+t.size,p)!=t.box.begin()+t.size)return false;
    int go=distance[t.at()][p],e=go+home(p)-home(t.at());
    if(t.detour+e>detour_cap||2*home(p)<=e)return false;
    if(!t.reserve.append(weight[p],dur[p],go,home(p)))return false;
    t.detour+=e;t.saving+=2*home(p)-e;
    t.box[t.size++]=p;
    return true;
  }
  Tour greed(int start,const array<char,V>& available)const{
    Tour current=first(start);
    for(;;){
      Tour pick;double gain=-1.;
      for(int p:near[current.at()])if(available[p]){
        auto can=current;
        if(!append(can,p,0))continue;
        double g=2*home(p)/(1.+sqrt(double(weight[p])))+(dur[p]>10000?.14:0.);
        if(g>gain){gain=g;pick=can;}
      }
      if(gain<0.)return current;
      current=pick;
    }
  }
  Tour search(int start,const array<char,V>& available,Clock::time_point deadline,int width=14)const{
    auto best=greed(start,available);
    vector<Tour> layer{first(start)};
    auto rank=[](const Tour& t){
      long long left=0;
      for(int i=0;i<t.size;++i)left+=min(15000LL,t.reserve.layer[i].margin);
      return 1.*t.saving+.03*home(t.at())+.00007*left;
    };
    for(int depth=1;depth<MAX_BOX&&Clock::now()<deadline;++depth){
      vector<Tour> next;
      for(const auto& t:layer)for(int p:near[t.at()])if(available[p]){
        ++probes;
        Tour q=t;
        if(!append(q,p,4))continue;
        if(q.saving>best.saving)best=q;
        next.push_back(q);
      }
      if(next.empty())break;
      auto cmp=[&](const auto& a,const auto& b){return rank(a)>rank(b);};
      if(int(next.size())>width){
        nth_element(next.begin(),next.begin()+width,next.end(),cmp);next.resize(width);
      }
      layer=std::move(next);
    }
    return best;
  }
  int alternate(int start,const array<char,V>& available)const{
    int best=-1;
    auto support=[&](int p){
      // Favor a bottom box that can carry more future cargo all the way home.
      return pair{dur[p]/home(p),home(p)};
    };
    for(int p:near[start])if(available[p]&&home(p)>=home(start)-2&&
        (best<0||support(p)>support(best)))best=p;
    return best;
  }
  pair<int,string> solve(bool beam,Clock::time_point deadline)const{
    array<char,V> remaining;
    remaining.fill(true);remaining[0]=false;
    string plan;
    int move=0,pos=0;
    auto route=[&](int target){
      // If both nonzero endpoints would cross the exit under vertical-first
      // traversal, take the same-length horizontal-first path instead.
      if(pos>0&&target>0&&pos%N==0&&target/N==0)
        for(;pos%N<target%N;++pos){plan+='R';++move;}
      for(;pos/N<target/N;pos+=N){plan+='D';++move;}
      for(;pos/N>target/N;pos-=N){plan+='U';++move;}
      for(;pos%N<target%N;++pos){plan+='R';++move;}
      for(;pos%N>target%N;--pos){plan+='L';++move;}
    };
    while(true){
      int start=-1;
      for(int p=1;p<V;++p)if(remaining[p]&&
          (start<0||pair{home(p),dur[p]}>pair{home(start),dur[start]}))start=p;
      if(start<0)break;
      auto trip=greed(start,remaining);
      if(beam&&Clock::now()<deadline){
        const int other=AHC049_ANCHORS?alternate(start,remaining):-1;
        trip=search(start,remaining,deadline,other<0?14:7);
        if(other>=0&&Clock::now()<deadline){
          auto q=search(other,remaining,deadline,7);
          if(q.saving>trip.saving)trip=q;
        }
      }
      for(int i=0;i<trip.size;++i){
        int p=trip.box[i];
        route(p);plan+='1';remaining[p]=false;
      }
      route(0);
    }
    assert(plan.size()<=2*N*N*N);
    return {move,std::move(plan)};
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

#ifndef AHC049_PARTITION_FILTER
#define AHC049_PARTITION_FILTER 1
#endif
namespace reverse_trips {
using Clock=std::chrono::steady_clock;
using Trip=std::vector<int>;
using Groups=std::vector<Trip>;
constexpr int max_local=11;
constexpr int INF=1'000'000;

// A suffix starting at 'first' has remaining distance l, and moment
// S = sum(weight[p] * remaining distance after p). It is already feasible
// for all of its own boxes. A new bottom box b only needs durability[b]>S.
// Its insertion changes no suffix box's load or travel.
struct Label {int moment=0,tail=0;uint64_t chain=0;};
struct Stats {
    uint64_t labels=0,transitions=0,pruned=0,partition_work=0;
    int calls=0,complete=0,cut=0,single_changes=0,pair_changes=0;
    int saved=0,max_size=0;
};

struct Exact {
    // Returns false if a label is dominated at the same subset and first
    // position. Ordering by distance keeps this frontier linearly ordered.
    static bool insert(std::vector<Label>& a,Label x) {
        auto it=std::lower_bound(a.begin(),a.end(),x.tail,[](const Label& a,int t){
            return a.tail<t;
        });
        if(it!=a.begin()&&std::prev(it)->moment<=x.moment)return false;
        if(it!=a.end()&&it->tail==x.tail&&it->moment<=x.moment)return false;
        auto end=it;
        while(end!=a.end()&&end->moment>=x.moment)++end;
        it=a.erase(it,end);
        a.insert(it,x);return true;
    }

    struct Solved {
        int moves=INF;
        Groups groups;
    };

    template<class Graph>
    std::optional<Solved> run(const Graph& graph,const Trip& box,bool partition,
             Clock::time_point deadline,Stats& meter,uint64_t limit=160'000,
             std::vector<int>* each_subset=nullptr) {
        const int n=box.size(),full=(1<<n)-1;
        assert(n>0&&n<=max_local);
        ++meter.calls;meter.max_size=std::max(meter.max_size,n);
        for(int x:occupied)frontier[x].clear();
        occupied.clear();
        std::fill(best.begin(),best.begin()+full+1,INF);
        best[0]=0;
        std::array<int,max_local> origin,w,d;
        std::array<std::array<int,max_local>,max_local> path{};
        for(int u=0;u<n;++u) {
            origin[u]=graph.home(box[u]);w[u]=graph.weight[box[u]];d[u]=graph.dur[box[u]];
            for(int v=0;v<n;++v)path[u][v]=graph.distance[box[u]][box[v]];
            const int idx=(1<<u)*max_local+u;
            occupied.push_back(idx);
            frontier[idx].push_back({w[u]*origin[u],origin[u],uint64_t(u)});
        }
        uint64_t done=0;
        for(int mask=1;mask<=full;++mask) {
            if((mask&31)==0&&Clock::now()>=deadline) {++meter.cut;return std::nullopt;}
            for(int bits=mask;bits;bits&=bits-1) {
                const int u=std::countr_zero(uint32_t(bits));
                for(const Label& label:frontier[mask*max_local+u]) {
                    if(++done>limit){++meter.cut;return std::nullopt;}
                    ++meter.labels;
                    const int current=origin[u]+label.tail;
                    if(current<best[mask])best[mask]=current,word[mask]=label.chain;
                    for(int free=full^mask;free;free&=free-1) {
                        const int v=std::countr_zero(uint32_t(free));
                        if(d[v]<=label.moment)continue;
                        ++meter.transitions;
                        int t=label.tail+path[u][v],z=label.moment+w[v]*t;
                        int id=(mask|(1<<v))*max_local+v;
                        auto& vset=frontier[id];
                        if(vset.empty()) occupied.push_back(id);
                        if(!insert(vset,{z,t,(label.chain<<4)|uint64_t(v)}))++meter.pruned;
                    }
                }
            }
        }
        if(each_subset) each_subset->assign(best.begin(),best.begin()+full+1);
        auto unpack=[&](int bits) {
            auto c=word[bits];
            Trip one;
            for(int i=0;i<std::popcount(uint32_t(bits));++i) {
                one.push_back(box[c&15]);c>>=4;
            }
            return one;
        };
        if(!partition) {
            ++meter.complete;
            return Solved{best[full],best[full]==INF?Groups{}:Groups{unpack(full)}};
        }

        // Lowest bit symmetry prevents ordering identical sets of trips twice.
        partition_cost[0]=0;
#if AHC049_PARTITION_FILTER
        std::array<std::vector<int>,max_local> usable;
        std::array<int,1<<max_local> far;
        far[0]=0;
        // Preserve descending subset order so an equal-cost partition keeps
        // exactly the same chosen grouping as in full submask enumeration.
        for(int b=full;b;--b)if(best[b]!=INF)usable[std::countr_zero(uint32_t(b))].push_back(b);
#endif
        for(int mask=1;mask<=full;++mask) {
            if((mask&31)==0&&Clock::now()>=deadline) {++meter.cut;return std::nullopt;}
            const int head=mask&-mask,rest=mask^head;
            int score=INF,subset=0;
            auto offer=[&](int s){const int v=best[s]+partition_cost[mask^s];
                if(v<score)score=v,subset=s;};
#if AHC049_PARTITION_FILTER
            const int pin=std::countr_zero(uint32_t(head));
            far[mask]=std::max(origin[pin],far[rest]);
            if(best[mask]==2*far[mask]) {
                // Any partition visits the farthest box in a complete trip.
                // Full mask is the first candidate in the exact tie order.
                partition_cost[mask]=best[mask];choose[mask]=mask;
                continue;
            }
            const auto& pool=usable[pin];
            const int enumerated=1<<std::popcount(uint32_t(rest));
            if(int(pool.size())<enumerated) {
                meter.partition_work+=pool.size();
                for(int s:pool)if((s&mask)==s)offer(s);
            } else {
                meter.partition_work+=enumerated;
                for(int b=rest;;b=(b-1)&rest) {
                    offer(b|head);
                    if(!b)break;
                }
            }
#else
            for(int b=rest;;b=(b-1)&rest) {
                ++meter.partition_work;
                offer(b|head);
                if(!b)break;
            }
#endif
            assert(score<INF&&subset>0);
            partition_cost[mask]=score;choose[mask]=subset;
        }
        Groups group;
        for(int mask=full;mask;) {
            const int child=choose[mask];
            group.push_back(unpack(child));mask^=child;
        }
        ++meter.complete;
        return Solved{partition_cost[full],std::move(group)};
    }
private:
    std::vector<std::vector<Label>> frontier=
         std::vector<std::vector<Label>>((1<<max_local)*max_local);
    std::vector<int> occupied;
    std::array<int,1<<max_local> best{},partition_cost{},choose{};
    std::array<uint64_t,1<<max_local> word{};
};

template<class Graph>
int steps(const Graph& g,const Trip& t) {
    if(t.empty())return 0;
    int ans=g.home(t.front())+g.home(t.back());
    for(size_t i=1;i<t.size();++i)ans+=g.distance[t[i-1]][t[i]];
    return ans;
}
template<class Graph>
int steps(const Graph& g,const Groups& plans) {
    int n=0;
    for(const auto& t:plans)n+=steps(g,t);
    return n;
}
inline uint64_t signature(const Groups& groups) {
    uint64_t h=0xcbf29ce484222325ull;
    for(const auto& t:groups)if(!t.empty()) {
        h=(h^0xffffu)*0x100000001b3ull;
        for(int b:t)h=(h^uint64_t(b))*0x100000001b3ull;
    }
    return h;
}
inline uint64_t label(const Trip& a,const Trip& b) {
    std::array<int,max_local> one{};
    int n=0;
    for(int i:a)one[n++]=i;
    for(int i:b)one[n++]=i;
    std::sort(one.begin(),one.begin()+n);
    uint64_t h=0xcbf29ce484222325ull;
    for(int i=0;i<n;++i) h=(h^unsigned(one[i]))*0x100000001b3ull;
    return h;
}

template<class Graph>
int checked_steps(const Graph& g,const Trip& trip) {
    if(trip.empty())return 0;
    int p=trip.back(),len=g.home(p),moment=g.weight[p]*len;
    for(int i=int(trip.size())-2;i>=0;--i) {
        int v=trip[i];
        if(moment>=g.dur[v])return INF;
        len+=g.distance[v][p];moment+=g.weight[v]*len;p=v;
    }
    return len+g.home(p);
}

template<class Graph>
Exact::Solved local_pair(const Graph& g,const Trip& a,const Trip& b,Stats& meter,
                         Clock::time_point deadline) {
    Exact::Solved plan{steps(g,a)+steps(g,b),Groups{a,b}};
    ++meter.calls;
    auto consider=[&](const Trip& x,const Trip& y) {
        ++meter.transitions;
        int p=checked_steps(g,x);
        if(p>=plan.moves)return;
        int q=p+checked_steps(g,y);
        if(q<plan.moves)plan={q,Groups{x,y}};
    };
    for(int arm=0;arm<2;++arm) {
        const auto& from=arm?b:a;
        const auto& to=arm?a:b;
        auto next=to;next.push_back(0);
        for(int i=0;i<int(from.size());++i) {
            auto after=from;
            after.erase(after.begin()+i);
            for(int insert=0;insert<=int(to.size());++insert) {
                auto q=to;
                q.insert(q.begin()+insert,from[i]);
                if(arm)consider(q,after);
                else consider(after,q);
            }
        }
    }
    for(int i=0;i<int(a.size());++i)for(int j=0;j<int(b.size());++j) {
        auto x=a,y=b;
        std::swap(x[i],y[j]);consider(x,y);
    }
    ++meter.complete;
    return plan;
}

template<class Graph,class Set>
Groups improve_windows(const Graph& g,Groups plan,Clock::time_point deadline,Stats& stat,
                       bool use_pairs,Set& tried,bool local=false) {
    Exact solver;
    for(auto& x:plan) {
        if(Clock::now()>=deadline) return plan;
        if(x.size()<=1||x.size()>max_local)continue;
        auto best=solver.run(g,x,false,deadline,stat);
        const int old=steps(g,x);
        if(best && best->moves<old) {
            ++stat.single_changes;stat.saved+=old-best->moves;
            x.swap(best->groups.front());
        }
    }
    if(!use_pairs)return plan;
    auto pair_possible=[&](const Trip& a,const Trip& b) {
        int near=10000;
        for(int x:a)for(int y:b)
            if(g.dur[x]>g.weight[y]*g.home(y)||g.dur[y]>g.weight[x]*g.home(x))
                near=std::min(near,int(g.distance[x][y]));
        return near;
    };
    for(int pass=0;pass<(local?16:4)&&Clock::now()<deadline;++pass) {
        struct Pair{int priority,a,b;};
        std::vector<Pair> list;
        const int S=plan.size();
        for(int a=0;a<S;++a)if(!plan[a].empty())for(int b=a+1;b<S;++b)if(!plan[b].empty()) {
            const int count=plan[a].size()+plan[b].size();
            if(count>max_local)continue;
            const int d=pair_possible(plan[a],plan[b]);
            if(d>10)continue;
            const int old=steps(g,plan[a])+steps(g,plan[b]);
            const int span=std::max(g.home(plan[a].front()),g.home(plan[b].front()));
            list.push_back({9*d-count-(old-2*span)/6,a,b});
        }
        std::sort(list.begin(),list.end(),[](const Pair& a,const Pair& b){
            return std::tuple(a.priority,a.a,a.b)<std::tuple(b.priority,b.a,b.b);
        });
        int changes=0;
        for(auto [__,a,b]:list) {
            if(Clock::now()>=deadline) break;
            if(plan[a].empty()||plan[b].empty()||plan[a].size()+plan[b].size()>max_local)continue;
            if(pair_possible(plan[a],plan[b])>10)continue;
            const auto key=local?signature(Groups{plan[a],plan[b]}):label(plan[a],plan[b]);
            if(!tried.insert(key).second)continue;
            const int old=steps(g,plan[a])+steps(g,plan[b]);
            std::optional<Exact::Solved> candidate;
            if(local) candidate=local_pair(g,plan[a],plan[b],stat,deadline);
            else {
                auto q=plan[a];q.insert(q.end(),plan[b].begin(),plan[b].end());
                candidate=solver.run(g,q,true,deadline,stat);
            }
            if(!candidate || candidate->moves>=old)continue;
            stat.saved+=old-candidate->moves;++stat.pair_changes;++changes;
            assert(!candidate->groups.empty());
            plan[a]=std::move(candidate->groups[0]);
            if(candidate->groups.size()>1)plan[b]=std::move(candidate->groups[1]);
            else plan[b].clear();
            for(size_t j=2;j<candidate->groups.size();++j)plan.push_back(std::move(candidate->groups[j]));
        }
        if(!changes)break;
    }
    return plan;
}
}

namespace portfolio {
using reverse_trips::Trip;
using reverse_trips::Groups;

Groups trips(const string& cmd) {
    Groups a;
    Trip one;
    int pos=0;
    for(char c:cmd) {
        if(c=='1') {one.push_back(pos);continue;}
        int delta=c=='U'?-N:c=='D'?N:c=='L'?-1:1;
        pos+=delta;
        if(pos==0&&!one.empty()){a.push_back(std::move(one));one={};}
    }
    assert(pos==0&&one.empty());
    return a;
}
string route(const Problem& p,const Groups& groups) {
    int pos=0;
    string plan;
    auto go=[&](int y){
        if(pos>0&&y>0&&pos%N==0&&y/N==0)
            for(;pos%N<y%N;++pos)plan+='R';
        for(;pos/N<y/N;pos+=N)plan+='D';
        for(;pos/N>y/N;pos-=N)plan+='U';
        for(;pos%N<y%N;++pos)plan+='R';
        for(;pos%N>y%N;--pos)plan+='L';
    };
    std::array<bool,V> seen{};
    int picked=0;
    for(const auto& t:groups)if(!t.empty()) {
        Reserve safe;
        for(int x:t) {
            assert(x>0&&!seen[x]);
            const int travel=pos?p.distance[pos][x]:p.home(x);
            const bool ok=safe.append(p.weight[x],p.dur[x],travel,p.home(x));
            assert(ok);
            go(x);plan+='1';seen[x]=true;++picked;
        }
        go(0);
    }
    assert(picked==V-1&&plan.size()<=2*N*N*N);
    return plan;
}

std::optional<Groups> wider(const Problem& p,int width,int variant,Clock::time_point deadline) {
    Groups groups;
    array<char,V> available;
    available.fill(true);available[0]=false;
    for(;;) {
        if(Clock::now()>=deadline)return std::nullopt;
        int start=-1;
        for(int x=1;x<V;++x)if(available[x]&&
            (start<0||pair{p.home(x),p.dur[x]}>pair{p.home(start),p.dur[start]}))start=x;
        if(start<0)break;
        int other=p.alternate(start,available);
        if(variant) {
            int alt=-1;
            auto priority=[&](int a) {
                if(variant==1)return std::pair(p.dur[a]-p.home(a)*90,p.home(a));
                return std::pair(p.dur[a]/p.home(a),-p.weight[a]);
            };
            for(int x:p.near[start])if(available[x]&&p.home(x)>=p.home(start)-variant-1)
                if(alt<0||priority(x)>priority(alt))alt=x;
            if(alt>0)other=alt;
        }
        auto q=p.search(start,available,deadline,other<0?width:width/2);
        if(other>=0&&Clock::now()<deadline) {
            auto r=p.search(other,available,deadline,width-width/2);
            if(r.saving>q.saving)q=r;
        }
        Trip boxes(q.box.begin(),q.box.begin()+q.size);
        for(int x:boxes)available[x]=false;
        groups.push_back(std::move(boxes));
    }
    return groups;
}
}


#ifndef AHC049_ARM
#define AHC049_ARM 4
#endif
#ifndef AHC049_UNIT
int main(){
   const auto deadline=Clock::now()+chrono::milliseconds(1680);
   ios::sync_with_stdio(false);cin.tie(nullptr);
   Problem p;p.read();
   auto original=p.solve(false,deadline);
   const int singles_or_greedy=original.first;
   auto beam=p.solve(true,deadline);
   if(beam.first<original.first)original=std::move(beam);
   auto plan=portfolio::trips(original.second);
   using reverse_trips::steps;
   assert(steps(p,plan)==original.first);
   const int warm=original.first;
   const auto warm_signature=reverse_trips::signature(plan);
   reverse_trips::Stats stat;
   int extended=0,before=warm;
   constexpr int arm=AHC049_ARM;
   if(arm==3||arm==4||arm==5) {
       const auto pre=deadline-chrono::milliseconds(arm==3?0:320);
       for(auto [width,variant]:std::vector<std::pair<int,int>>{{28,0},{48,1},{72,0},{96,2},{114,1}}) {
           if(Clock::now()>=pre)break;
           auto other=portfolio::wider(p,width,variant,pre);
           if(!other)break;
           ++extended;
           if(steps(p,*other)<steps(p,plan))plan.swap(*other);
       }
   }
   before=steps(p,plan);
   if(arm==1||arm==2||arm==4||arm==5) {
       std::unordered_set<uint64_t> tried;
       if(Clock::now()<deadline)
           plan=reverse_trips::improve_windows(p,std::move(plan),deadline,stat,arm!=1,tried,arm==5);
   }
   const int total=steps(p,plan);
   string answer=portfolio::route(p,plan);
   assert(int(answer.size())-V+1==total);
#ifdef AHC049_DIAGNOSTIC
   cerr<<"CARGO "<<total<<' '<<singles_or_greedy<<' '<<warm<<' '<<warm_signature<<' '<<before<<' '
       <<extended<<' '<<p.probes<<' '<<stat.calls<<' '<<stat.complete<<' '<<stat.cut<<' '
       <<stat.single_changes<<' '<<stat.pair_changes<<' '<<stat.saved<<' '<<stat.labels<<' '
       <<stat.transitions<<' '<<stat.pruned<<' '<<stat.partition_work<<' '<<stat.max_size<<'\n';
#endif
   for(char x:answer)cout<<x<<'\n';
}
#endif
