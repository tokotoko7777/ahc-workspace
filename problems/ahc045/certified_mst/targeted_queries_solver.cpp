// AHC045 replayable, oracle-certified tree exchange; derived from own MIT baseline.
// https://github.com/tokotoko7777/ahc-workspace/blob/ef908953cb79d12f7f5f71ef4aaef53d45fc4c04/problems/ahc045/main.cpp
#pragma GCC optimize("O3")
#ifndef AHC045_CUT_FOCUS
#define AHC045_CUT_FOCUS 1
#endif
#ifndef AHC045_ARM
#define AHC045_ARM 2
#endif
#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <limits>
#include <numeric>
#include <set>
#include <tuple>
#include <utility>
#include <vector>
// Source: https://github.com/tokotoko7777/ahc-workspace/blob/ef908953cb79d12f7f5f71ef4aaef53d45fc4c04/library/hilbert-order.hpp
#include <cassert>
#include <cstdint>
// Pre-contest public source (created with generative AI):
// https://github.com/tokotoko7777/ahc-precontest-kit/blob/main/library/hilbert-order.hpp

// 2次元の点を、近い点どうしが近い番号になりやすいHilbert順へ変換する。
// x, y は 0 <= x,y < 2^bits、bits は1以上31以下。
// 戻り値の大小で点をsortすれば、空間的にまとまった1次元順序を作れる。
//
// 使い方:
// sort(points.begin(), points.end(), [](auto a, auto b) {
//   return hilbert_order_2d(a.x, a.y, 10) <
//          hilbert_order_2d(b.x, b.y, 10);
// });
inline std::uint64_t hilbert_order_2d(std::uint32_t x, std::uint32_t y,
                                      int bits) {
  assert(1 <= bits && bits <= 31);
  const std::uint32_t size = std::uint32_t{1} << bits;
  assert(x < size && y < size);

  const std::uint32_t mask = size - 1;
  std::uint64_t order = 0;
  for (std::uint32_t side = size >> 1; side > 0; side >>= 1) {
    const std::uint32_t right = (x & side) != 0;
    const std::uint32_t top = (y & side) != 0;
    order += std::uint64_t{side} * side * ((3 * right) ^ top);

    if (top == 0) {
      if (right == 1) {
        x = mask - x;
        y = mask - y;
      }
      const std::uint32_t temporary = x;
      x = y;
      y = temporary;
    }
  }
  return order;
}
#if !defined(AHC045_DISCOUNT_ONLY) && !defined(AHC045_ORDINAL)
#define AHC045_ORDINAL
#endif
#ifdef AHC045_ORDINAL
// Source: https://github.com/tokotoko7777/ahc-workspace/blob/ef908953cb79d12f7f5f71ef4aaef53d45fc4c04/library/bounded-order-projection.hpp
#include <algorithm>
#include <cassert>
#include <type_traits>
#include <utility>
#include <vector>

// Cyclic pair projections for a bounded ordinal fit. Each pair (a,b)
// requests value[a] >= value[b]. This is a bounded-work approximation,
// not a certificate of global feasibility or a least-squares optimum.
template<class Real>
void project_bounded_order(std::vector<Real>& value,const std::vector<Real>& lower,
                           const std::vector<Real>& upper,
                           const std::vector<std::pair<int,int>>& constraints,
                           int sweeps) {
    static_assert(std::is_floating_point_v<Real>);
    assert(value.size()==lower.size() && value.size()==upper.size() && sweeps>=0);
    for(int pass=0;pass<sweeps;++pass) for(auto [a,b]:constraints) {
        assert(0<=a && a<int(value.size()) && 0<=b && b<int(value.size()));
        if(value[a]>=value[b]) continue;
        const Real lo=std::max(lower[a],lower[b]);
        const Real hi=std::min(upper[a],upper[b]);
        if(lo<=hi) value[a]=value[b]=std::clamp((value[a]+value[b])*Real(.5),lo,hi);
    }
}
#endif


#include <algorithm>
#include <cassert>
#include <chrono>
#include <cstdint>
#include <limits>
#include <tuple>
#include <utility>
#include <vector>

// Constraints are directed: (e,f) means f is earlier than e in the exact
// canonical complete-graph Kruskal ordering. Each nonempty range must come
// from at least one whole earlier-edge path connecting e's endpoints.
namespace certified_mst {
using Edge = std::pair<int,int>;
using Clock = std::chrono::steady_clock;

inline int edge_id(int a,int b,int n) {
    if(a>b) std::swap(a,b);
    return a*n+b;
}

struct Stats {
    int first_bad=0, swaps=0, inserted_bad=0, remaining=0, exhausted=0, dead=0;
    std::uint64_t checked=0;
};

struct WitnessIndex {
    const std::vector<Edge>& ordered;
    std::vector<int> begin,end;
    inline bool rejected(int x) const {return begin[x]>=0;}
    WitnessIndex(int n,const std::vector<Edge>& sorted)
       :ordered(sorted),begin(n*n,-1),end(n*n,-1) {
        assert(std::is_sorted(sorted.begin(),sorted.end()));
        for(int i=0;i<int(sorted.size());++i) {
            int x=sorted[i].first;
            if(begin[x]<0) begin[x]=i;
            end[x]=i+1;
        }
    }
};

inline Stats repair(int n,const std::vector<int>& members,std::vector<Edge>& edges,
                    const std::vector<float>& cost,const WitnessIndex& witness,
                    Clock::time_point deadline,std::vector<std::pair<int,int>>* history=nullptr) {
    Stats result;
    const int count=members.size();
    if(count<=2) return result;
    assert(int(edges.size())==count-1);
    std::vector<int> index(n,-1),current(edges.size()),bad;
    for(int i=0;i<count;++i) index[members[i]]=i;
    for(int i=0;i<count-1;++i) {
        int e=edge_id(edges[i].first,edges[i].second,n);
        current[i]=e;
        if(witness.rejected(e)) bad.push_back(i);
    }
    result.first_bad=bad.size();
    if(bad.empty()) return result;

    std::vector<int> head(count),to(2*(count-1)),next(to.size()),parent(count),
                     from(count),until(count),cursor(count),stack;
    stack.reserve(count);
    // Even ties strictly decrease the canonical Kruskal-rank sum. A deadline
    // and proposal cap are production safeguards, not correctness assumptions.
    constexpr int swap_limit=8192;
    while(!bad.empty() && result.swaps<swap_limit) {
        if(Clock::now()>=deadline) {++result.exhausted;break;}
        std::fill(head.begin(),head.end(),-1);
        for(int i=0;i<count-1;++i) {
            int a=index[current[i]/n],b=index[current[i]%n];
            assert(a>=0 && b>=0);
            to[2*i]=b;next[2*i]=head[a];head[a]=2*i;
            to[2*i+1]=a;next[2*i+1]=head[b];head[b]=2*i+1;
        }
        parent[0]=-1;from[0]=0;cursor=head;
        int tick=1;
        stack.push_back(0);
        while(!stack.empty()) {
            int v=stack.back(),i=cursor[v];
            if(i<0) {until[v]=tick;stack.pop_back();continue;}
            cursor[v]=next[i];
            int u=to[i];
            if(u==parent[v]) continue;
            parent[u]=v;
            from[u]=tick++;
            stack.push_back(u);
        }
        assert(tick==count);
        std::tuple<int,float,int,int> key={2,0,0,0};
        int slot=-1,repl=-1;
        for(int j=0;j<int(bad.size());++j) {
            int i=bad[j],e=current[i];
            int a=index[e/n],b=index[e%n],child=(parent[a]==b?a:b);
            auto side=[&](int v) {return from[child]<=from[v] && from[v]<until[child];};
            for(int k=witness.begin[e];k<witness.end[e];++k) {
                int f=witness.ordered[k].second;
                ++result.checked;
                int x=index[f/n],y=index[f%n];
                if(x<0 || y<0 || side(x)==side(y)) continue;
                const auto merit=std::tuple(int(witness.rejected(f)),cost[f]-cost[e],f,e);
                if(merit<key) {key=merit;slot=j;repl=f;}
            }
        }
        if(slot<0) {++result.dead;break;}
        int i=bad[slot],e=current[i];
        if(history) history->emplace_back(e,repl);
        current[i]=repl;
        edges[i]={repl/n,repl%n};
        ++result.swaps;
        if(witness.rejected(repl)) ++result.inserted_bad;
        else {bad[slot]=bad.back();bad.pop_back();}
    }
    result.remaining=bad.size();
    return result;
}
}

struct Box {
    int lx,rx,ly,ry;
    int x() const {return (lx+rx)/2;}
    int y() const {return (ly+ry)/2;}
};

using Edges=std::vector<std::pair<int,int>>;
struct Model {
    int n,m,budget,limit,width,used=0,extra_projection=0;
    const certified_mst::Clock::time_point stop=
        certified_mst::Clock::now()+std::chrono::milliseconds(1710);
    bool room() const {return certified_mst::Clock::now()<stop;}
    std::vector<int> sizes;
    std::vector<Box> pos;
    std::vector<float> cost,lower,upper;
    std::vector<unsigned char> hit;
    std::vector<std::pair<int,int>> inequalities;
    int edge(int a,int b) const {if(a>b) std::swap(a,b);return a*n+b;}
    float length(int a,int b) const {return cost[edge(a,b)];}
    void measure() {
        cost.resize(n*n);lower.resize(n*n);upper.resize(n*n);hit.resize(n*n);
        for(int a=0;a<n;++a) for(int b=a+1;b<n;++b) {
            const auto& p=pos[a];const auto& q=pos[b];
            auto norm=[](int x,int y) {return std::sqrt(double(1LL*x*x+1LL*y*y));};
            int k=edge(a,b);
            lower[k]=float(std::floor(norm(std::max({0,p.lx-q.rx,q.lx-p.rx}),
                                     std::max({0,p.ly-q.ry,q.ly-p.ry}))));
            upper[k]=float(std::floor(norm(std::max(p.rx-q.lx,q.rx-p.lx),
                                     std::max(p.ry-q.ly,q.ry-p.ly))));
            cost[k]=std::max(lower[k],std::min(upper[k],float(norm(p.x()-q.x(),p.y()-q.y()))));
        }
    }
    std::pair<double,Edges> mst(const std::vector<int>& group,bool export_edges) const {
        const int count=group.size();
        std::vector<float> key(count,std::numeric_limits<float>::infinity());
        std::vector<int> parent(count,-1);
        std::vector<bool> used(count,false);
        Edges result;
        if(export_edges) result.reserve(count-1);
        key[0]=0;
        double sum=0;
        for(int j=0;j<count;++j) {
            int at=-1;
            for(int i=0;i<count;++i) if(!used[i] && (at<0 || key[i]<key[at])) at=i;
            used[at]=true;sum+=key[at];
            if(j && export_edges) result.emplace_back(group[parent[at]],group[at]);
            for(int i=0;i<count;++i) if(!used[i]) {
                float z=length(group[at],group[i]);
                if(z<key[i]) key[i]=z,parent[i]=at;
            }
        }
        return {sum,std::move(result)};
    }
    std::vector<std::vector<int>> groups() const {
        std::vector<std::vector<int>> best;
        double value=std::numeric_limits<double>::infinity();
        for(int mode=0;mode<16;++mode) {
            std::vector<std::pair<std::uint64_t,int>> sorted;
            for(int j=0;j<n;++j) {
                int a=pos[j].x(),b=pos[j].y();
                if(mode&1) std::swap(a,b);
                if(mode&2) a=10000-a;
                if(mode&4) b=10000-b;
                sorted.emplace_back(hilbert_order_2d(a,b,14),j);
            }
            std::sort(sorted.begin(),sorted.end());
            std::vector<int> group_order(m);
            std::iota(group_order.begin(),group_order.end(),0);
            if(mode&8) std::stable_sort(group_order.begin(),group_order.end(),[&](int a,int b) {
                return sizes[a]>sizes[b];
            });
            std::vector<std::vector<int>> own(m);
            double total=0;
            int k=0;
            for(int g:group_order) {
                auto& row=own[g];
                for(int j=0;j<sizes[g];++j) row.push_back(sorted[k++].second);
                total+=mst(row,false).first;
            }
            if(total<value) value=total,best=std::move(own);
        }
        return best;
    }
    Edges query(const std::vector<int>& part,bool train) {
        ++used;
        std::cout<<"? "<<part.size();
        for(int x:part) std::cout<<' '<<x;
        std::cout<<'\n'<<std::flush;
        const int l=part.size();
        Edges answer;
        for(int j=1,a,b;j<l;++j) {
            if(!(std::cin>>a>>b) || a<0 || b<0) std::exit(1);
            answer.emplace_back(a,b);
            if(train) hit[edge(a,b)]=1;
        }
#ifdef AHC045_ORDINAL
        if(train) {
            std::vector<std::vector<std::pair<int,int>>> branching(l);
            for(auto [a,b]:answer) {
                int i=std::find(part.begin(),part.end(),a)-part.begin();
                int j=std::find(part.begin(),part.end(),b)-part.begin();
                int k=edge(a,b);
                branching[i].emplace_back(j,k);branching[j].emplace_back(i,k);
            }
            for(int from=0;from<l;++from) {
                std::vector<int> path;
                auto visit=[&](auto&& self,int v,int p) -> void {
                    if(v>from && path.size()>1)
                        for(int e:path) inequalities.emplace_back(edge(part[from],part[v]),e);
                    for(auto [u,e]:branching[v]) if(u!=p) {
                        path.push_back(e);self(self,u,v);path.pop_back();
                    }
                };
                visit(visit,from,-1);
            }
        }
#else
        (void)train;
#endif
        return answer;
    }
    void calibrate() {
        for(int i=0;i<n*n;++i) if(hit[i]) cost[i]=std::max(lower[i],.87f*cost[i]);
#ifdef AHC045_ORDINAL
        std::sort(inequalities.begin(),inequalities.end());
        inequalities.erase(std::unique(inequalities.begin(),inequalities.end()),inequalities.end());
        project_bounded_order(cost,lower,upper,inequalities,12);
#if AHC045_ARM == 1
        // Spending the same wall-time allowance on the old fit, same observations.
        // Stop on small residual, cap sweeps rather than intentionally waiting.
        for(int pass=0;pass<244 && room();++pass) {
            double max_violation=0;
            for(auto [a,b]:inequalities) max_violation=std::max(max_violation,double(cost[b])-cost[a]);
            if(max_violation<=.001) break;
            project_bounded_order(cost,lower,upper,inequalities,1);
            ++extra_projection;
        }
#endif
#endif
    }
    struct FocusChoice {
        std::vector<int> part;
        int a,b;
        float merit;
        bool picked=false;
    };

    std::vector<FocusChoice> endpoint_queries(const std::vector<std::vector<int>>& groups,
                     const std::set<std::vector<int>>& seen_prefix) const {
        certified_mst::WitnessIndex witness(n,inequalities);
        std::vector<float> var(n);
        for(int v=0;v<n;++v) {
            const auto& b=pos[v];
            const int dx=b.rx-b.lx,dy=b.ry-b.ly;
            var[v]=(dx*dx+dy*dy)/24.f;
        }
        std::vector<FocusChoice> result;
        for(const auto& c:groups) if(int(c.size())>limit && room()) {
            auto tree=mst(c,true).second;
            certified_mst::repair(n,c,tree,cost,witness,stop);
            std::vector<std::vector<int>> adj(n);
            for(auto [a,b]:tree) {
                adj[a].push_back(b);
                adj[b].push_back(a);
            }
            int tick=0;
            std::vector<int> parent(n,-1),tin(n,-1),tout(n,-1);
            auto dfs=[&](auto&& self,int v,int p) -> void {
                parent[v]=p;tin[v]=tick++;
                for(int x:adj[v]) if(x!=p) self(self,x,v);
                tout[v]=tick;
            };
            dfs(dfs,c.front(),-1);
            std::vector<std::pair<float,int>> ranked;
            ranked.reserve(c.size());
            for(auto [u,v]:tree) {
                if(!room()) break;
                const int child=(parent[u]==v?u:v);
                const int e=edge(u,v);
                auto side=[&](int w) {return tin[child]<=tin[w] && tin[w]<tout[child];};
                ranked.clear();
                for(int w:c) if(w!=u && w!=v) {
                    const bool with_u=side(u)==side(w);
                    const int replaced=with_u?u:v;
                    const int anchor=with_u?v:u;
                    const int f=edge(anchor,w);
                    if(witness.rejected(f)||upper[e]<=lower[f]) continue;
                    // A change to one endpoint shares an anchor. Only the changed
                    // endpoints' coordinate variances drive this crude ranking.
                    const float sigma=std::sqrt(var[replaced]+var[w]);
                    const float delta=cost[e]-cost[f];
                    const float promise=std::max(0.f,delta+.68f*sigma);
                    const float merit=promise*promise/(75.f+sigma+std::abs(delta));
                    if(merit>0.f) ranked.emplace_back(-merit,w);
                }
                if(ranked.empty()) continue;
                const auto cnt=std::min(size_t(limit-2),ranked.size());
                std::partial_sort(ranked.begin(),ranked.begin()+cnt,ranked.end());
                // Pad with ordinary nearest contenders to use the whole query.
                std::vector<int> part={u,v};
                for(size_t i=0;i<cnt;++i) part.push_back(ranked[i].second);
                if(part.size()<size_t(limit)) {
                    ranked.clear();
                    for(int w:c) if(std::find(part.begin(),part.end(),w)==part.end())
                        ranked.emplace_back(std::min(length(u,w),length(v,w)),w);
                    const auto need=limit-part.size();
                    std::partial_sort(ranked.begin(),ranked.begin()+need,ranked.end());
                    for(size_t i=0;i<need;++i) part.push_back(ranked[i].second);
                }
                std::sort(part.begin(),part.end());
                if(seen_prefix.count(part)) continue;
                // The top score was consumed before the optional padding list.
                float merit=0.f;
                for(int w:part) if(w!=u&&w!=v) {
                    const bool with_u=side(u)==side(w);
                    const int f=edge(with_u?v:u,w);
                    if(witness.rejected(f)||upper[e]<=lower[f]) continue;
                    const float sigma=std::sqrt(var[with_u?u:v]+var[w]);
                    const float delta=cost[e]-cost[f];
                    const float z=std::max(0.f,delta+.68f*sigma);
                    merit=std::max(merit,z*z/(75.f+sigma+std::abs(delta)));
                }
                result.push_back({std::move(part),u,v,merit});
            }
        }
        return result;
    }

    int focus_prefix=0,focus_tail=0,focus_count=0,focus_omits=0;
    void fit(const std::vector<std::vector<int>>& group,std::vector<Edges>& known) {
        std::set<std::vector<int>> seen,sent;
        std::vector<std::vector<int>> windows;
        for(int g=0;g<m;++g) {
            const auto& c=group[g];
            if(c.size()>=3 && int(c.size())<=limit && used<budget) {
                known[g]=query(c,false);
                auto ids=c;std::sort(ids.begin(),ids.end());sent.insert(std::move(ids));
            }
            if(int(c.size())<=limit) continue;
            for(int v:c) {
                std::vector<int> near=c;
                std::partial_sort(near.begin(),near.begin()+limit,near.end(),[&](int a,int b) {
                    return std::pair(length(v,a),a)<std::pair(length(v,b),b);
                });
                near.resize(limit);
                std::sort(near.begin(),near.end());
                if(seen.insert(near).second) windows.push_back(std::move(near));
            }
        }
        // The old scheduler never used replies when selecting query sets. Freeze
        // its whole order to guarantee the same prefix and total query count.
        std::vector<std::vector<int>> plan;
        std::vector<int> freq(n);
        while(used+int(plan.size())<budget && !windows.empty()) {
            int best=-1,idx=-1;
            for(int i=0;i<int(windows.size());++i) {
                int point=0;
                for(int v:windows[i]) point+=512/(1+freq[v]);
                if(point>best) best=point,idx=i;
            }
            for(int v:windows[idx]) ++freq[v];
            plan.push_back(std::move(windows[idx]));
            if(idx!=int(windows.size())-1) windows[idx]=std::move(windows.back());
            windows.pop_back();
        }
        focus_tail=std::min(110,int(plan.size())/3);
        const int fixed=int(plan.size())-focus_tail;
        for(int j=0;j<fixed;++j) {
            query(plan[j],true);
            sent.insert(plan[j]);
        }
        focus_prefix=used;
#if AHC045_CUT_FOCUS
        if(focus_tail>0 && room()) {
            auto orig=cost;
            calibrate();
            auto candidates=endpoint_queries(group,sent);
            cost.swap(orig); // One discount per edge; common final calibration.
            std::vector<int> seen_endpoint(n);
            for(int k=0;k<focus_tail && room();++k) {
                int best=-1;
                float merit=-1;
                for(int i=0;i<int(candidates.size());++i) {
                    const auto& c=candidates[i];
                    if(c.picked) continue;
                    float z=c.merit/(1.f+.24f*(seen_endpoint[c.a]+seen_endpoint[c.b]));
                    if(z>merit) best=i,merit=z;
                }
                if(best<0) break;
                auto& a=candidates[best];
                a.picked=true;
                if(!sent.insert(a.part).second) {--k;continue;}
                const auto proof=query(a.part,true);
                const int e=edge(a.a,a.b);
                bool present=false;
                for(auto [u,v]:proof) present|=(edge(u,v)==e);
                ++focus_count;
                focus_omits+=!present;
                ++seen_endpoint[a.a];
                ++seen_endpoint[a.b];
            }
        }
#endif
        for(int j=fixed;j<int(plan.size())&&used<focus_prefix+focus_tail;++j)
            if(sent.insert(plan[j]).second) query(plan[j],true);
        // If some focused sets duplicate tail sets, the duplicate already counted
        // as a focused query. Remaining original tail has enough unseen sets.
        assert(used==focus_prefix+focus_tail);
        calibrate();
    }

};

#ifndef AHC045_UNIT
int main() {
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    Model model;
    if(!(std::cin>>model.n>>model.m>>model.budget>>model.limit>>model.width)) return 1;
    model.sizes.resize(model.m);
    model.pos.resize(model.n);
    for(auto& i:model.sizes) std::cin>>i;
    for(auto& p:model.pos) std::cin>>p.lx>>p.rx>>p.ly>>p.ry;
    model.measure();
    auto group=model.groups();
    std::vector<Edges> known(model.m);
    model.fit(group,known);
    certified_mst::Stats sum;
#if AHC045_ARM == 2
    certified_mst::WitnessIndex witness(model.n,model.inequalities);
    for(int g=0;g<model.m;++g) if(known[g].empty() && group[g].size()>1) {
        known[g]=model.mst(group[g],true).second;
        const auto stats=certified_mst::repair(model.n,group[g],known[g],model.cost,witness,model.stop);
        sum.first_bad+=stats.first_bad;
        sum.swaps+=stats.swaps;
        sum.inserted_bad+=stats.inserted_bad;
        sum.remaining+=stats.remaining;
        sum.exhausted+=stats.exhausted;
        sum.dead+=stats.dead;
        sum.checked+=stats.checked;
    }
#endif
    std::cout<<"!\n";
    for(int g=0;g<model.m;++g) {
        const auto& c=group[g];
        for(int i=0;i<int(c.size());++i) std::cout<<c[i]<<(i+1==int(c.size())?'\n':' ');
        if(known[g].empty()) known[g]=model.mst(c,true).second;
        for(auto [a,b]:known[g]) std::cout<<a<<' '<<b<<'\n';
    }
    std::cout<<std::flush;
#ifdef AHC045_DIAGNOSTIC
    std::cerr<<"FOCUS "<<model.focus_prefix<<' '<<model.focus_tail<<' '
             <<model.focus_count<<' '<<model.focus_omits<<'\n';
    std::cerr<<"CERT "<<model.used<<' '<<model.inequalities.size()<<' '
             <<model.extra_projection<<' '<<sum.first_bad<<' '<<sum.swaps<<' '
             <<sum.inserted_bad<<' '<<sum.remaining<<' '<<sum.exhausted<<' '
             <<sum.dead<<' '<<sum.checked<<'\n';
#endif
}

#endif
