#pragma once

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
#define AHC049_PARTITION_FILTER 2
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
#if AHC049_PARTITION_FILTER == 2
        // Work by the smallest ID of the trip containing the smallest
        // unassigned ID. A remainder has only larger IDs, so its value
        // is already final. Enumerate feasible trips and only compatible
        // remainders, rather than visiting infeasible submasks.
        std::fill(partition_cost.begin()+1,partition_cost.begin()+full+1,INF);
        for(int bit=n-1;bit>=0;--bit) {
            const int head=1<<bit,higher=full^((head<<1)-1);
            if(Clock::now()>=deadline){++meter.cut;return std::nullopt;}
            for(int upper=higher;;upper=(upper-1)&higher) {
                const int use=upper|head;
                const int v=best[use];
                if(v<INF) {
                    const int free=higher^upper;
                    meter.partition_work+=1<<std::popcount(uint32_t(free));
                    for(int rest=free;;rest=(rest-1)&free) {
                        const int m=use|rest,c=v+partition_cost[rest];
                        if(c<partition_cost[m])partition_cost[m]=c,choose[m]=use;
                        if(!rest)break;
                    }
                }
                if(!upper)break;
            }
        }
#else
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
#endif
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
