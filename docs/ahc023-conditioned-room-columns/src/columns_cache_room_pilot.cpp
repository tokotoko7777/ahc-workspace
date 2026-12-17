#ifndef ROOM_COND_MODE
#define ROOM_COND_MODE 1
#endif
#ifndef ROOM_FAST_COORD23
#define ROOM_FAST_COORD23 1
#endif
#define ROOM_STOCK_PREFIX 1
#include <cstdlib>
static int ROOM_STOCK_MODE=2;
#define A23_SPLIT_MODE 3
#define A23_SPLIT_SHADOW 0
#define A23_EARLY_ADAPT 0
#define A23_EARLY_FOLLOW 0
#define A23_EARLY_ISLAND_ONLY 0
#define A23_BATCH_BOUND 0
#define A23_BATCH_COMPARE 0
#define A23_STAG_DELTA 3
#define A23_STAG_PATTERN 0
#define A23_BATCH_GEOM 2
#define A23_BATCH_WINDOW 18
#define A23_BATCH_LANES 6
#define A23_BATCH_PLANTS 1
#define A23_BATCH_MASKS 2
#define A23_BATCH_MODE 7
#define A23_BATCH_CHECK 0
#define A23_SHARED_RENT 14
#define A23_GRAPH_REGRAFT 1
#define A23_TOTAL 1700
#define GRAPH_MS 670
#pragma GCC optimize("O3")
#define A23_ARM 3
#define A23_CHANGE 375
#define A23_STYLE 31
#define A23_FLAT 1
#define A23_DIRTY 1
#define A23_CERT_EVERY 14
#pragma GCC optimize("O3")
#ifndef A23_CERTIFICATE
#define A23_CERTIFICATE 1
#endif
#ifndef A23_CERT_EVERY
#define A23_CERT_EVERY 11
#endif
#pragma GCC optimize("O3")
#ifndef A23_FINISH_PASS
#define A23_FINISH_PASS 1
#endif
#ifndef A23_GRAPH_ADAPT
#define A23_GRAPH_ADAPT 0
#endif
#ifndef A23_CROPMASK
#define A23_CROPMASK 1
#endif
#ifndef A23_WCACHE
#define A23_WCACHE 1
#endif
#ifndef A23_ANNEAL
#define A23_ANNEAL 1
#endif
#ifndef A23_FORCED_FAMILY
#define A23_FORCED_FAMILY 0
#endif
#ifndef A23_EXACT_PAIR
#define A23_EXACT_PAIR 0
#endif
#ifndef A23_LEAF_FLOW
#define A23_LEAF_FLOW 0
#endif
#ifndef A23_FX_ALIGN
#define A23_FX_ALIGN 0
#endif
#ifndef A23_ALIGN_MODE
#define A23_ALIGN_MODE 2
#endif
#ifndef A23_ALIGN
#define A23_ALIGN 0
#endif
#ifndef A23_RENT
#define A23_RENT 0
#endif
#ifndef A23_DIRTY
#define A23_DIRTY 0
#endif
#ifndef A23_FLAT
#define A23_FLAT 0
#endif
#ifndef A23_TYPES
#define A23_TYPES 192
#endif
#ifndef A23_GATE_RANK
#define A23_GATE_RANK 2
#endif
#ifndef A23_STYLE
#define A23_STYLE 0
#endif
#ifndef A23_LIMIT
#define A23_LIMIT 12
#endif
#ifndef A23_DEPTH
#define A23_DEPTH 4
#endif
#ifndef A23_CHANGE
#define A23_CHANGE 200
#endif
#ifndef A23_FX_CHANGE
#define A23_FX_CHANGE 0
#endif
#ifndef A23_ARM
#define A23_ARM 0
#endif
#ifndef A23_FX_GRAPH
#define A23_FX_GRAPH 0
#endif
#ifndef A23_FX_TREE
#define A23_FX_TREE 0
#endif
#ifndef A23_SHARE
#define A23_SHARE 1
#endif
#ifndef A23_TOTAL
#define A23_TOTAL 1700
#endif

#ifndef AHC_SINGLE_BLOCKER_INDEX_HPP
#define AHC_SINGLE_BLOCKER_INDEX_HPP
#include <algorithm>
#include <cassert>
#include <vector>
namespace one_gate {
// A support group of zero means ANY (already reachable). A support group of
// one means impossible with one removal. Other groups contain sorted item IDs.
// Nodes are closed by at most one item. Removing item g opens its closed nodes;
// for this problem a crop occupies only one cell, per phase. Consequently each
// distinct nonnegative item ID must occur at most once in a graph.
struct Atlas {
    std::vector<int> group;
    std::vector<std::vector<int>> ids;
    Atlas()=default;
    Atlas(const std::vector<std::vector<int>>& graph,int root,const std::vector<int>& owner)
        :group(graph.size(),-1),ids(2) {
        const int n=group.size();
        assert(n==int(owner.size()));
        std::vector<int> q(n);
        auto explore=[&](int u,int mark){
            int len=1;q[0]=u;group[u]=mark;
            for(int j=0;j<len;++j)for(int v:graph[q[j]])if(group[v]<0&&owner[v]<0)
                q[len++]=v,group[v]=mark;
        };
        if(owner[root]<0)explore(root,0);
        for(int u=0;u<n;++u)if(owner[u]<0&&group[u]<0){
            const int p=ids.size();ids.emplace_back();explore(u,p);
        }
        for(int u=0;u<n;++u)if(owner[u]>=0){
            bool exterior=u==root;
            for(int v:graph[u])exterior|=group[v]==0;
            if(!exterior){group[u]=1;continue;}
            for(int v:graph[u])if(owner[v]<0&&group[v]>1)ids[group[v]].push_back(owner[u]);
            group[u]=ids.size();ids.push_back({owner[u]});
        }
        for(auto& e:ids){std::sort(e.begin(),e.end());e.erase(std::unique(e.begin(),e.end()),e.end());}
    }
    bool supports(int v,int id) const {
        if(group[v]==0)return true;
        const auto& r=ids[group[v]];
        return std::binary_search(r.begin(),r.end(),id);
    }
    template<class F> void common(int v,const Atlas& other,F&& fn) const {
        const int a=group[v],b=other.group[v];
        if(a==1||b==1||(a==0&&b==0))return;
        const auto& x=ids[a];const auto& y=other.ids[b];
        if(!a){for(int q:y)fn(q);return;}
        if(!b){for(int q:x)fn(q);return;}
        int i=0,j=0;
        while(i<int(x.size())&&j<int(y.size())){
            if(x[i]<y[j])++i;else if(y[j]<x[i])++j;
            else {fn(x[i]);++i;++j;}
        }
    }
};
} // namespace one_gate
#endif

#ifndef FAST_PICKER
#define FAST_PICKER 1
#endif
#ifndef GRAPH_REPACK
#define GRAPH_REPACK 1
#endif
#ifndef SLAB_FREQ
#define SLAB_FREQ 5
#endif
#ifndef SLAB_CELLS
#define SLAB_CELLS 24
#endif
#ifndef SLAB_ORDER
#define SLAB_ORDER 3
#endif
#ifndef GRAPH_MS
#define GRAPH_MS 360
#endif
// Generated by scripts/bundle.py; edit the original source.
// Library repository: https://github.com/tokotoko7777/ahc-workspace
// MIT License
// 
// Copyright (c) 2026 tokotoko7777 and contributors
// 
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
// 
// The above copyright notice and this permission notice shall be included in all
// copies or substantial portions of the Software.
// 
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
// SOFTWARE.

#pragma GCC optimize("O3")
#include <bits/stdc++.h>
// https://github.com/tokotoko7777/ahc-workspace
#include <array>
#include <bit>
#include <cassert>
#include <cstdint>
#include <algorithm>
#include <vector>
namespace ahc_harvest {
constexpr int LANES=8,MAXMASK=1<<LANES,MAXTIMES=30;
struct Stage {
    unsigned eligible=0;
    // Initial entries of prefix list are the yields of 0..capacity distinct
    // jobs at this date, in order of the highest yield first.
    int cap=0;
    std::array<int,LANES+1> value{};
    std::array<unsigned,LANES> require{};
};
struct Result {
    int value=-1,states=0,transitions=0;
    std::array<unsigned,MAXTIMES> today{};
};
template<class Stop>
Result schedule(const std::vector<Stage>& days,int n,unsigned final,Stop&& stop) {
    assert(n>=0&&n<=LANES&&final<(1u<<n)&&days.size()<=MAXTIMES);
    Result result;
    if(!final){result.value=0;return result;}
    const int M=1<<n;
    int old[MAXMASK],cur[MAXMASK];uint8_t last[MAXTIMES][MAXMASK]{};
    std::fill_n(old,M,-1);old[0]=0;
    int live[MAXMASK]={0},count=1;
    for(int d=0;d<int(days.size());++d){
        if(stop())return result;
        const auto& a=days[d];
        const unsigned permit=a.eligible&final;
        if(!permit||a.cap<=0)continue;
        std::copy_n(old,M,cur);
        unsigned depends[MAXMASK]{};
        for(unsigned k=permit;k;k=(k-1)&permit){
            const unsigned bit=k&(-k);
            depends[k]=a.require[std::countr_zero(bit)]&final;
        }
        // Union each subset's prerequisites from its lower-value predecessors.
        for(unsigned k=0;k<=permit;++k)if((k&~permit)==0&&k){
            const unsigned bit=k&(-k);
            depends[k]|=depends[k^bit];
        }
        const int lastCount=count;
        for(int j=0;j<lastCount;++j){
            const unsigned b=live[j];
            const unsigned left=permit&~b;
            if(!left)continue;
            ++result.states;
            for(unsigned k=left;k;k=(k-1)&left){
                const unsigned z=b|k;
                const int t=std::popcount(k);
                if(t>a.cap||(depends[k]&~z))continue;
                ++result.transitions;
                const int value=old[b]+a.value[t];
                if(value>cur[z]){
                    if(cur[z]<0)live[count++]=z;
                    cur[z]=value;last[d][z]=uint8_t(k);
                }
            }
        }
        std::copy_n(cur,M,old);
    }
    result.value=old[final];
    if(result.value<0)return result;
    unsigned todo=final;
    for(int d=int(days.size())-1;d>=0;--d){
        const unsigned z=last[d][todo];
        result.today[d]=z;todo^=z;
    }
    assert(todo==0);
    return result;
}
inline Result greedy(const std::vector<Stage>& days,int n,unsigned final) {
    Result out;unsigned done=0;
    int value=0;
    for(int d=0;d<int(days.size())&&done!=final;++d){
        const auto& a=days[d];const unsigned ready=a.eligible&final&~done;
        int best=-1;unsigned chosen=0;
        for(unsigned k=ready;k;k=(k-1)&ready){
            const unsigned z=done|k;const int count=std::popcount(k);
            if(count>a.cap)continue;
            bool legal=true;
            for(unsigned todo=k;todo;todo&=todo-1)
                if(a.require[std::countr_zero(todo)]&final&~z){legal=false;break;}
            if(legal&&a.value[count]>best)best=a.value[count],chosen=k;
        }
        if(chosen){
            done|=chosen;value+=best;out.today[d]=chosen;
        }
    }
    out.value=done==final?value:-1;
    return out;
}
}

// https://github.com/tokotoko7777/ahc-workspace
#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <cstdint>
#include <vector>
namespace ahc_phase {
class Boundary {
    std::array<unsigned,8> edge{};
    // Roots touch this subset of managed cells. Existing required external
    // components (other than the root component) must touch some reached cell.
    unsigned rootCells=0, fixedClosed=0, insideNeed=0;
    bool impossible=false;
    int length=0;
    std::vector<unsigned> externalNeed;
public:
    struct Answer {unsigned reach;bool ok;};
    template<class U,class A,class B>
    Boundary(const std::vector<std::vector<int>>& g,int root,const std::vector<int>& cells,
              const U& closed,const A& plant,const B& harvest) {
        const int n=g.size();length=cells.size();
        assert(length<=8 && n<=400);
        std::array<int,400> index,component;
        index.fill(-1);component.fill(-1);
        for(int j=0;j<length;++j){
            const int v=cells[j];assert(index[v]<0);index[v]=j;
            if(closed[v])fixedClosed|=1u<<j;
            if(plant[v]||harvest[v])insideNeed|=1u<<j;
        }
        int count=0,queue[400];
        std::vector<unsigned> touches;std::vector<uint8_t> need;
        for(int v=0;v<n;++v)if(index[v]<0){
            if(closed[v]){
                if(plant[v]||harvest[v])impossible=true;
                continue;
            }
            if(component[v]>=0)continue;
            unsigned mask=0;bool required=false;
            int end=1;queue[0]=v;component[v]=count;
            for(int i=0;i<end;++i){
                const int u=queue[i];required|=plant[u]||harvest[u];
                for(int w:g[u]){
                    if(index[w]>=0)mask|=1u<<index[w];
                    else if(!closed[w]&&component[w]<0)component[w]=count,queue[end++]=w;
                }
            }
            ++count;touches.push_back(mask);need.push_back(required);
        }
        const int r=component[root],idx=index[root];
        if(idx>=0)rootCells=1u<<idx;
        else if(r>=0)rootCells=touches[r];
        for(int i=0;i<length;++i)for(int w:g[cells[i]])if(index[w]>=0)
            edge[i]|=1u<<index[w];
        for(int c=0;c<count;++c){
            const unsigned z=touches[c];
            for(unsigned b=z;b;b&=b-1)edge[std::countr_zero(b)]|=z;
            if(c!=r&&need[c]){
                if(!z)impossible=true;else externalNeed.push_back(z);
            }
        }
        std::sort(externalNeed.begin(),externalNeed.end());
        externalNeed.erase(std::unique(externalNeed.begin(),externalNeed.end()),externalNeed.end());
    }
    Answer solve(unsigned closed)const {
        const unsigned mask=((1u<<length)-1)&~(closed|fixedClosed);
        unsigned visited=rootCells&mask,open=visited;
        while(open){
            const unsigned v=std::countr_zero(open);open&=open-1;
            const unsigned discover=edge[v]&mask&~visited;
            visited|=discover;open|=discover;
        }
        bool ok=!impossible&&(insideNeed&~visited)==0;
        if(ok)for(unsigned u:externalNeed)if(!(u&visited)){ok=false;break;}
        return {visited,ok};
    }
    int allClosedAlready()const{return fixedClosed;}
};
}

#include <algorithm>
#include <iostream>
#include <queue>
#include <string>
#include <vector>
// #include "../../library/calendar-interval-packing.hpp" (expanded)
// begin: library/calendar-interval-packing.hpp
#ifndef AHC_BUNDLE_D848A8890C19640D394722B43E4CAE2B850DA111162E66B42377D30AD9080437
#define AHC_BUNDLE_D848A8890C19640D394722B43E4CAE2B850DA111162E66B42377D30AD9080437
// Source repository: https://github.com/tokotoko7777/ahc-workspace

#include <cassert>
#include <cstdint>
#include <span>
#include <vector>

// Weighted interval scheduling on the integer days 1..horizon. Intervals
// are inclusive, so [1,3] cannot share a resource with [3,5].
class CalendarIntervalPacking {
    struct Job {int id,first; std::int64_t value;};
    std::vector<std::vector<Job>> by_end_;
public:
    explicit CalendarIntervalPacking(int horizon):by_end_(horizon+1) {assert(horizon>=0);}
    void add(int id,int first,int last,std::int64_t value) {
        assert(1<=first && first<=last && last<int(by_end_.size()));
        by_end_[last].push_back({id,first,value});
    }
    struct Plan {std::int64_t value=0;std::vector<int> jobs;};
    // blackout[day]!=0 disallows any selected interval covering that day.
    // allowed(id) can exclude a job used by a different resource.
    template<class Allowed>
    Plan best(std::span<const unsigned char> blackout, Allowed allowed) const {
        const int n=by_end_.size()-1;
        assert(int(blackout.size())==n+1);
        std::vector<int> prefix(n+1), prev(n+1);
        std::vector<const Job*> chosen(n+1);
        std::vector<std::int64_t> score(n+1);
        for(int d=1;d<=n;++d) {
            prefix[d]=prefix[d-1]+(blackout[d]!=0);
            score[d]=score[d-1];
            prev[d]=d-1;
            for(const auto& job:by_end_[d]) if(prefix[d]==prefix[job.first-1] && allowed(job.id)) {
                auto v=score[job.first-1]+job.value;
                if(v>score[d]) {score[d]=v;chosen[d]=&job;prev[d]=job.first-1;}
            }
        }
        Plan result{score[n],{}};
        for(int d=n;d>0;d=prev[d]) if(chosen[d]) result.jobs.push_back(chosen[d]->id);
        return result;
    }
};
#endif  // AHC_BUNDLE_D848A8890C19640D394722B43E4CAE2B850DA111162E66B42377D30AD9080437
// end: library/calendar-interval-packing.hpp
#if defined(AHC023_SIBLING_FLOW) || A23_LEAF_FLOW
// #include "../../library/parallel-interval-packing.hpp" (expanded)
// begin: library/parallel-interval-packing.hpp
#ifndef AHC_BUNDLE_931354AB6F49883496D531D66F5D2B1B712B181FEA3B8EDAC8DB36AEF27775D3
#define AHC_BUNDLE_931354AB6F49883496D531D66F5D2B1B712B181FEA3B8EDAC8DB36AEF27775D3
// Source repository: https://github.com/tokotoko7777/ahc-workspace

#include <algorithm>
#include <cassert>
#include <vector>
// #include "min-cost-flow.hpp" (expanded)
// begin: library/min-cost-flow.hpp
#ifndef AHC_BUNDLE_66CDEE5F1989CCC334353DC728B6AD68533029C4642E5E10F5379C580335D385
#define AHC_BUNDLE_66CDEE5F1989CCC334353DC728B6AD68533029C4642E5E10F5379C580335D385
// Source repository: https://github.com/tokotoko7777/ahc-workspace
#include <algorithm>
#include <cassert>
#include <functional>
#include <limits>
#include <queue>
#include <type_traits>
#include <utility>
#include <vector>
// Pre-contest public source (created with generative AI):
// https://github.com/tokotoko7777/ahc-precontest-kit/blob/main/library/min-cost-flow.hpp

// 非負コスト辺用の、potential + Dijkstraによる最小費用流。
// add_edgeには cost >= 0 の辺だけを渡す。この制約により初期Bellman-Fordを省く。
// 使い方:
// MinCostFlow<int, long long> flow(n);
// flow.add_edge(from, to, capacity, cost);
// auto [sent, minimum_cost] = flow.flow(source, sink, wanted_flow);
template <class Capacity, class Cost>
struct MinCostFlow {
  static_assert(std::is_signed<Cost>::value,
                "Cost must be signed because reverse edges have negative cost");

  struct Edge {
    int to;
    int reverse_index;
    Capacity capacity;
    Cost cost;
  };

  struct EdgeInfo {
    int from;
    int to;
    Capacity capacity;
    Capacity flow;
    Cost cost;
  };

  int n;
  std::vector<std::vector<Edge>> graph;
  std::vector<std::pair<int, int>> edge_positions;
  bool already_run = false;

  explicit MinCostFlow(int vertex_count)
      : n(vertex_count), graph(vertex_count) {
    assert(vertex_count >= 0);
  }

  int add_edge(int from, int to, Capacity capacity, Cost cost) {
    assert(!already_run);
    assert(0 <= from && from < n && 0 <= to && to < n);
    assert(capacity >= Capacity{} && cost >= Cost{});
    const int index = static_cast<int>(edge_positions.size());
    edge_positions.push_back({from, static_cast<int>(graph[from].size())});
    const int from_index = static_cast<int>(graph[from].size());
    int to_index = static_cast<int>(graph[to].size());
    if (from == to) ++to_index;
    graph[from].push_back({to, to_index, capacity, cost});
    graph[to].push_back({from, from_index, Capacity{}, -cost});
    return index;
  }

  EdgeInfo get_edge(int index) const {
    assert(0 <= index && index < static_cast<int>(edge_positions.size()));
    const auto [from, position] = edge_positions[index];
    const Edge& edge = graph[from][position];
    const Edge& reverse = graph[edge.to][edge.reverse_index];
    return {from, edge.to, edge.capacity + reverse.capacity,
            reverse.capacity, edge.cost};
  }

  // 最大 flow_limit だけ流し、{実際に流せた量, 最小費用} を返す。
  // 安全な十分大きい値を infinity に渡す。1つのインスタンスにつき1回だけ呼べる。
  std::pair<Capacity, Cost> flow(
      int source, int sink, Capacity flow_limit,
      Cost infinity = std::numeric_limits<Cost>::max() / 4) {
    assert(!already_run);
    already_run = true;
    assert(0 <= source && source < n && 0 <= sink && sink < n);
    assert(source != sink && flow_limit >= Capacity{});

    Capacity total_flow{};
    Cost total_cost{};
    std::vector<Cost> potential(n, Cost{});
    std::vector<Cost> distance(n);
    std::vector<int> previous_vertex(n);
    std::vector<int> previous_edge(n);
    using QueueEntry = std::pair<Cost, int>;

    while (total_flow < flow_limit) {
      std::fill(distance.begin(), distance.end(), infinity);
      distance[source] = Cost{};
      std::priority_queue<QueueEntry, std::vector<QueueEntry>,
                          std::greater<QueueEntry>>
          queue;
      queue.push({Cost{}, source});

      while (!queue.empty()) {
        const auto [current_distance, vertex] = queue.top();
        queue.pop();
        if (distance[vertex] < current_distance) continue;
        for (int index = 0; index < static_cast<int>(graph[vertex].size());
             ++index) {
          const Edge& edge = graph[vertex][index];
          if (edge.capacity == Capacity{}) continue;
          const Cost next_distance = current_distance + edge.cost +
                                     potential[vertex] - potential[edge.to];
          if (distance[edge.to] <= next_distance) continue;
          distance[edge.to] = next_distance;
          previous_vertex[edge.to] = vertex;
          previous_edge[edge.to] = index;
          queue.push({next_distance, edge.to});
        }
      }
      if (distance[sink] == infinity) break;

      for (int vertex = 0; vertex < n; ++vertex) {
        if (distance[vertex] != infinity) potential[vertex] += distance[vertex];
      }
      Capacity pushed = flow_limit - total_flow;
      for (int vertex = sink; vertex != source;
           vertex = previous_vertex[vertex]) {
        pushed = std::min(
            pushed,
            graph[previous_vertex[vertex]][previous_edge[vertex]].capacity);
      }
      for (int vertex = sink; vertex != source;
           vertex = previous_vertex[vertex]) {
        Edge& edge = graph[previous_vertex[vertex]][previous_edge[vertex]];
        edge.capacity -= pushed;
        graph[edge.to][edge.reverse_index].capacity += pushed;
      }
      total_flow += pushed;
      total_cost += static_cast<Cost>(pushed) * potential[sink];
    }
    return {total_flow, total_cost};
  }
};
#endif  // AHC_BUNDLE_66CDEE5F1989CCC334353DC728B6AD68533029C4642E5E10F5379C580335D385
// end: library/min-cost-flow.hpp

// Maximum-weight fixed, inclusive intervals on identical interchangeable lanes.
// Returns indices into jobs organized by lane. Each job is used at most once.
// Weights are nonnegative and must not exceed the inclusive interval length.
struct ParallelIntervalJob { int start,end,weight; };
inline std::vector<std::vector<int>> pack_parallel_intervals(
    int horizon,int lanes,const std::vector<ParallelIntervalJob>& jobs) {
    assert(horizon>0 && lanes>0);
    MinCostFlow<int,long long> network(horizon+2);
    for(int day=1;day<=horizon;++day) network.add_edge(day,day+1,lanes,1);
    for(auto [s,e,w]:jobs) {
        assert(1<=s && s<=e && e<=horizon && 0<=w && w<=e-s+1);
        network.add_edge(s,e+1,1,e-s+1-w);
    }
    auto [sent,cost]=network.flow(1,horizon+1,lanes);
    assert(sent==lanes); // idle edges can always carry all lanes
    std::vector<std::vector<int>> result(lanes);
    std::vector<int> last(lanes);
    std::vector<int> chosen;
    for(int j=0;j<int(jobs.size());++j)
        if(network.get_edge(horizon+j).flow) chosen.push_back(j);
    std::sort(chosen.begin(),chosen.end(),[&](int a,int b){
        return jobs[a].start<jobs[b].start;
    });
    // Every cut is crossed by exactly lanes units; therefore the selected
    // intervals have maximum overlap <= lanes and first available lane works.
    long long benefit=0;
    for(int j:chosen) {
        auto [s,e,w]=jobs[j];
        int k=0;
        while(k<lanes && last[k]>=s) ++k;
        assert(k<lanes);
        result[k].push_back(j);
        last[k]=e;
        benefit+=w;
    }
    assert(benefit==1LL*horizon*lanes-cost);
    return result;
}
#endif  // AHC_BUNDLE_931354AB6F49883496D531D66F5D2B1B712B181FEA3B8EDAC8DB36AEF27775D3
// end: library/parallel-interval-packing.hpp
#endif

#if !defined(AHC023_PHASE_WINDOWS) && !defined(AHC023_CLOSED_WINDOWS) && !defined(AHC023_STATIC_LEAVES)
#define AHC023_PHASE_WINDOWS
#endif

struct Crop {int start,end;};
struct Task {int crop,cell,start;};

#ifndef AHC023_GATE_POLICY
#define AHC023_GATE_POLICY 4
#endif
static_assert(0<=AHC023_GATE_POLICY && AHC023_GATE_POLICY<=4);

namespace gate_lns {
using namespace std;
using Clock=chrono::steady_clock;
constexpr int LAST=100;

struct Mask {
    uint64_t a=0,b=0;
    void set(int d) {
        if(d<64)a|=UINT64_C(1)<<d;
        else b|=UINT64_C(1)<<(d-64);
    }
    bool has(int d) const {
        return (d<64 ? a>>d : b>>(d-64))&1;
    }
    void merge(Mask z) {a|=z.a;b|=z.b;}
    Mask operator^(Mask z) const {return {a^z.a,b^z.b};}
};
struct Phases {
    Mask plant,harvest;
    void merge(Phases z) {plant.merge(z.plant);harvest.merge(z.harvest);}
};
struct Slot {int id,p;};

class CalendarPicker {
    const vector<Crop>& crop;
    int t;
    vector<vector<int>> byEnd;
    vector<vector<pair<int,vector<int>>>> byType;
    uint8_t firstGroup[LAST+2][LAST+2]{};
public:
    CalendarPicker(int t,const vector<Crop>& crop):crop(crop),t(t),byEnd(t+1),byType(t+1){
        for(int i=0;i<int(crop.size());++i)byEnd[crop[i].end].push_back(i);
        if constexpr(FAST_PICKER){
            vector<vector<vector<int>>> pool(t+1,vector<vector<int>>(t+1));
            for(int i=0;i<int(crop.size());++i)pool[crop[i].end][crop[i].start].push_back(i);
            for(int e=1;e<=t;++e)for(int s=1;s<=e;++s)if(!pool[e][s].empty())
                byType[e].emplace_back(s,move(pool[e][s]));
            for(int e=1;e<=t;++e){
                int g=0;
                for(int d=1;d<=t+1;++d){
                    while(g<int(byType[e].size())&&byType[e][g].first<d)++g;
                    firstGroup[e][d]=g;
                }
            }
        }
    }
    pair<int,vector<Slot>> solve(int lo,int hi,Phases ancestor,Phases child,
                                 const vector<int>& owner,int reuse) const {
        assert(1<=lo&&hi<=t);
        if(lo>hi)return {0,{}};
        int latest[LAST+1]{},dp[LAST+1]{},take[LAST+1],plant[LAST+1];
        int last=0;
        for(int d=lo;d<=hi;++d) {
            if(!ancestor.plant.has(d))last=d;
            latest[d]=last;
        }

        int firstAfter[LAST+2];
        firstAfter[hi+1]=hi+1;
        for(int d=hi;d>=lo;--d)firstAfter[d]=ancestor.plant.has(d)?firstAfter[d+1]:d;
        int lastPlant=0,lastHarvest=0;
        for(int d=1;d<=hi;++d) {
            if(child.plant.has(d))lastPlant=d;
            if(d>=lo) {
                dp[d]=dp[d-1];take[d]=-1;
                if(!ancestor.harvest.has(d)) {
                    const int threshold=max({lo,lastPlant,lastHarvest+1});
                    if constexpr(FAST_PICKER){
                        const auto& jobs=byType[d];
                        const int first=firstAfter[threshold];
                        if(first<=d)for(int groupIndex=firstGroup[d][first];groupIndex<int(jobs.size());++groupIndex){
                            const auto& [s,group]=jobs[groupIndex];
                            const int p=latest[s];
                            assert(p>=threshold);
                            const int score=dp[p-1]+d-s+1;
                            if(score<dp[d]||(score==dp[d]&&(take[d]<0||group.front()>=take[d])))continue;
                            auto id=find_if(group.begin(),group.end(),[&](int j){return owner[j]<0||owner[j]==reuse;});
                            if(id!=group.end()&&(score>dp[d]||*id<take[d]))dp[d]=score,take[d]=*id,plant[d]=p;
                        }
                    }else for(int j:byEnd[d]) {
                        if(owner[j]>=0 && owner[j]!=reuse)continue;
                        const int s=crop[j].start,p=latest[s];
                        if(p<threshold)continue;
                        const int score=dp[p-1]+d-s+1;
                        if(score>dp[d])dp[d]=score,take[d]=j,plant[d]=p;
                    }
                }
            }
            if(child.harvest.has(d))lastHarvest=d;
        }
        vector<Slot> result;
        for(int d=hi;d>=lo;) {
            if(take[d]<0){--d;continue;}
            result.push_back({take[d],plant[d]});
            d=plant[d]-1;
        }
        reverse(result.begin(),result.end());
        return {dp[hi],std::move(result)};
    }
};

struct Diagnostic {
    int initial=0,shared=0,raw=0,fallback=0;
    int singles=0,single_accept=0;
    int tried=0,built=0,usable=0,accepted=0,jointGain=0,opened=0;
};
struct Rng {
    uint64_t state=0x1e016c11ca3e7315ULL;
    uint64_t next(){
        state^=state<<13;state^=state>>7;state^=state<<17;
        return state;
    }
    int index(int n){return next()%unsigned(n);}
};

class Planner {
    const vector<Crop>& crop;
    const vector<int>& parent;
    const vector<vector<int>>& children;
    vector<Mask> pref;
    vector<Phases> ownBlock,subEvents;
    vector<vector<int>> subLeaves;
    vector<int> initialRank;
    int root,t;
    struct DeadLane {
        Phases up,down;
        vector<uint64_t> available;
        int value=-1;
    };
    vector<DeadLane> dead;
    vector<int> typeOf,availableCount;
    vector<uint64_t> globalTypes;
    int deadHit=0,deadTest=0,deadSave=0;
    void initDeadCache(){
        int uniq=0;
        int id[LAST+1][LAST+1]{};
        typeOf.resize(crop.size());
        for(int j=0;j<int(crop.size());++j){
            const auto [s,e]=crop[j];
            if(!id[s][e])id[s][e]=++uniq;
            typeOf[j]=id[s][e]-1;
        }
        dead.resize(lane.size());
        availableCount.resize(uniq);
        globalTypes.resize((uniq+63)/64);
        for(int j=0;j<int(owner.size());++j)if(owner[j]<0)book(j,1);
    }
    void book(int id,int delta) {
        const int k=typeOf[id],count=availableCount[k]+delta;
        assert(count>=0);
        if((availableCount[k]>0)!=(count>0))globalTypes[k>>6]^=uint64_t(1)<<(k&63);
        availableCount[k]=count;
    }
    static bool sameOrStricter(Phases old,Phases now){
        return !(old.plant.a&~now.plant.a)&&!(old.plant.b&~now.plant.b)
            && !(old.harvest.a&~now.harvest.a)&&!(old.harvest.b&~now.harvest.b);
    }
    bool cachedReject(int v,int weight,Phases up,Phases down) {
        const auto& c=dead[v];
        ++deadTest;
        if(c.value<0||c.value>weight||!sameOrStricter(c.up,up)||!sameOrStricter(c.down,down))
            return false;
        for(int i=0;i<int(globalTypes.size());++i)if(globalTypes[i]&~c.available[i])return false;
        for(auto z:lane[v]){
            const int p=typeOf[z.id];
            if(!(c.available[p>>6]>>(p&63)&1))return false;
        }
        ++deadHit;
        return true;
    }
    void rememberBound(int v,int value,Phases up,Phases down) {
        auto& c=dead[v];c.value=value;c.up=up;c.down=down;c.available=globalTypes;
        for(auto z:lane[v]){
            const int p=typeOf[z.id];
            c.available[p>>6]|=uint64_t(1)<<(p&63);
        }
        ++deadSave;
    }

    int weight(int j)const{return crop[j].end-crop[j].start+1;}

    Mask within(int l,int r)const {
        return l>r ? Mask{} : pref[r]^pref[l-1];
    }
    void refresh(int v) {
        ownBlock[v]={};
        subEvents[v]={};
        for(Slot x:lane[v]){
            const int e=crop[x.id].end;
            ownBlock[v].plant.merge(within(x.p+1,e));
            ownBlock[v].harvest.merge(within(x.p,e-1));
            subEvents[v].plant.set(x.p);
            subEvents[v].harvest.set(e);
        }
        for(int c:children[v])subEvents[v].merge(subEvents[c]);
    }
    void setLane(int v,vector<Slot> next) {
        for(auto x:lane[v]){book(x.id,1);owner[x.id]=-1;}
        lane[v]=std::move(next);
        for(auto x:lane[v]){
            assert(owner[x.id]<0);
            owner[x.id]=v;book(x.id,-1);
        }
        for(int a=v;a>=0;a=parent[a])refresh(a);
    }
    pair<int,vector<Slot>> fit(int v,int l,int r,bool reuse)const {
        Phases up,down;
        for(int a=parent[v];a>=0;a=parent[a])up.merge(ownBlock[a]);
        for(int c:children[v])down.merge(subEvents[c]);
        return picker.solve(l,r,up,down,owner,reuse?v:-1);
    }
    int laneWeight(int v)const {
        int s=0;for(auto a:lane[v])s+=weight(a.id);return s;
    }
public:

    int cacheHits()const{return deadHit;}
    int cacheQueries()const{return deadTest;}
    int cacheRecords()const{return deadSave;}
    vector<vector<Slot>> lane;
    vector<int> owner;
    CalendarPicker picker;
    Diagnostic diag;
    Planner(int root,int t,const vector<Crop>& crop,const vector<int>& parent,
            const vector<vector<int>>& child,const vector<int>& order,const vector<Task>& initial)
        :crop(crop),parent(parent),children(child),pref(t+1),ownBlock(parent.size()),
         subEvents(parent.size()),subLeaves(parent.size()),initialRank(parent.size()),root(root),t(t),
         lane(parent.size()),owner(crop.size(),-1),picker(t,crop) {
        for(int i=0;i<int(order.size());++i)initialRank[order[i]]=i;
        for(int d=1;d<=t;++d){pref[d]=pref[d-1];pref[d].set(d);}
        for(auto a:initial){lane[a.cell].push_back({a.crop,a.start});owner[a.crop]=a.cell;}
        for(auto it=order.rbegin();it!=order.rend();++it) {
            int v=*it;sort(lane[v].begin(),lane[v].end(),[](Slot a,Slot b){return a.p<b.p;});
            refresh(v);
            if(child[v].empty())subLeaves[v].push_back(v);
            for(int u:child[v])subLeaves[v].insert(subLeaves[v].end(),subLeaves[u].begin(),subLeaves[u].end());
        }
        initDeadCache();
        diag.initial=total();
    }
    int total() const{
        int s=0;for(int v=0;v<int(lane.size());++v)s+=laneWeight(v);return s;
    }
    vector<Task> tasks()const{
        vector<Task> a;
        for(int v=0;v<int(lane.size());++v)for(auto x:lane[v])a.push_back({x.id,v,x.p});
        return a;
    }
    bool reopt(int v,bool keepTie=false) {
        ++diag.singles;
        const int old=laneWeight(v);

        Phases up,down;
        for(int a=parent[v];a>=0;a=parent[a])up.merge(ownBlock[a]);
        for(int c:children[v])down.merge(subEvents[c]);
        if(!keepTie&&cachedReject(v,old,up,down))return false;
        auto [value,next]=picker.solve(1,t,up,down,owner,v);
        if(!keepTie&&value<=old)rememberBound(v,value,up,down);

        if(value<old || (value==old && !keepTie))return false;
        diag.single_accept+=value>old;
        setLane(v,std::move(next));
        return true;
    }
    bool tryGate(int v,int k,const vector<int>& leaves) {
        assert(k>=0&&k<int(lane[v].size())&&!leaves.empty());
        ++diag.built;
        const Slot gate=lane[v][k];
        const int e=crop[gate.id].end;
        const int lo=k?crop[lane[v][k-1].id].end+1:1;
        const int hi=k+1<int(lane[v].size())?lane[v][k+1].p-1:t;

        vector<int> touched{v};
        touched.insert(touched.end(),leaves.begin(),leaves.end());
        vector<vector<Slot>> saved;
        int before=0;
        for(int u:touched){saved.push_back(lane[u]);before+=laneWeight(u);}
        auto remaining=lane[v];
        remaining.erase(remaining.begin()+k);
        setLane(v,std::move(remaining));
        for(int u:leaves)reopt(u,true);
        int opened=0;
        for(int u:leaves)for(auto x:lane[u]){
            const int d=crop[x.id].end;
            opened+= (gate.p<x.p && x.p<=e) || (gate.p<=d && d<e);
        }
        if(opened){
            ++diag.usable;
            auto [nw,fills]=fit(v,lo,hi,false);
            int after=nw;
            for(int u:touched)after+=laneWeight(u);
            if(after>before){
                auto next=lane[v];
                next.insert(next.begin()+k,fills.begin(),fills.end());
                setLane(v,std::move(next));
                ++diag.accepted;diag.jointGain+=after-before;diag.opened+=opened;
                return true;
            }
        }
        // Clear all current lanes before restoring any: a released crop ID
        // may temporarily have migrated to another lane in the transaction.
        for(int u:touched)setLane(u,{});
        for(int i=0;i<int(touched.size());++i)setLane(touched[i],std::move(saved[i]));
        return false;
    }
    bool tryBatch(int v,int k,vector<int> leaves,bool clear) {
        ++diag.built;
        assert(k>=0&&k<int(lane[v].size())&&!leaves.empty());
        const Slot gate=lane[v][k];
        const int e=crop[gate.id].end;
        const int lo=k?crop[lane[v][k-1].id].end+1:1;
        const int hi=k+1<int(lane[v].size())?lane[v][k+1].p-1:t;
        sort(leaves.begin(),leaves.end(),[&](int a,int b){return initialRank[a]<initialRank[b];});
        // Opposite order to the initial leaf greedy, for both arms.
        vector<int> touched{v};
        touched.insert(touched.end(),leaves.begin(),leaves.end());
        vector<vector<Slot>> saved;
        int before=0;
        for(int u:touched){saved.push_back(lane[u]);before+=laneWeight(u);}
        if(clear){
            auto remaining=lane[v];
            remaining.erase(remaining.begin()+k);
            setLane(v,std::move(remaining));
        }
        for(int u:leaves)setLane(u,{});
        for(int u:leaves){
            // All selected crop IDs are already released, so another leaf
            // can take an earlier leaf's best crop rather than its leftovers.
            ++diag.singles;
            auto [value,next]=fit(u,1,t,false);
            setLane(u,std::move(next));
        }
        int opened=0,after=0;
        for(int u:touched)after+=laneWeight(u);
        if(clear){
            for(int u:leaves)for(auto x:lane[u]) {
                const int d=crop[x.id].end;
                opened+= (gate.p<x.p && x.p<=e) || (gate.p<=d && d<e);
            }
            if(opened)++diag.usable;
            auto [nw,fills]=fit(v,lo,hi,false);
            after+=nw;
            if(after>before){
                auto next=lane[v];
                next.insert(next.begin()+k,fills.begin(),fills.end());
                setLane(v,std::move(next));
            }
        }
        if(after>before){
            ++diag.accepted;
            diag.jointGain+=after-before;
            diag.opened+=opened;
            return true;
        }
        for(int u:touched)setLane(u,{});
        for(int i=0;i<int(touched.size());++i)setLane(touched[i],std::move(saved[i]));
        return false;
    }
    int slabTried=0,slabAccepted=0,slabGain=0,slabCleared=0;
    bool proposeSlab(int v,Rng& rng) {
        ++slabTried;
        if(children[v].empty())return false;
        const int limit=SLAB_CELLS;
        int left=1,right=t;
        if(!lane[v].empty()&&rng.index(5)!=0){
            int j=rng.index(lane[v].size());
            const Slot c=lane[v][j];
            const int half=6+rng.index(18);
            left=max(1,c.p-half);
            right=min(t,crop[c.id].end+half);
        }else{
            left=1+rng.index(t-22);
            right=min(t,left+22+rng.index(35));
        }
        vector<int> cells{v}, depth{0};
        // Preserve a connected prefix inside this subtree; spread the cut across
        // sibling branches before filling individual lanes.
        for(int i=0;i<int(cells.size())&&int(cells.size())<limit;++i){
            const auto& ch=children[cells[i]];
            const int count=ch.size(),rotate=count?rng.index(count):0;
            for(int j=0;j<count&&int(cells.size())<limit;++j){
                cells.push_back(ch[(j+rotate)%count]);depth.push_back(depth[i]+1);
            }
        }
        int internal=0;for(int a:cells)internal+=!children[a].empty();
        if(cells.size()<4||internal<2)return false;
        vector<vector<Slot>> old;
        int initial=0,removed=0;
        for(int a:cells){
            auto s=lane[a],remain=s;initial+=laneWeight(a);
            remain.erase(remove_if(remain.begin(),remain.end(),[&](Slot x){
                return x.p>=left&&crop[x.id].end<=right;
            }),remain.end());
            removed+=s.size()-remain.size();
            old.push_back(move(s));setLane(a,move(remain));
        }
        vector<int> rank(cells.size());iota(rank.begin(),rank.end(),0);
        const int mode=SLAB_ORDER==3?rng.index(2):SLAB_ORDER==2?1:0;
        vector<uint64_t> tie(rank.size());for(auto& a:tie)a=rng.next();
        sort(rank.begin(),rank.end(),[&](int a,int b){
            return pair{mode?depth[a]:-depth[a],tie[a]}<pair{mode?depth[b]:-depth[b],tie[b]};
        });
        for(int i:rank) {
            int a=cells[i], lo=left, hi=right;
            for(auto x:lane[a]){
                const int d=crop[x.id].end;
                if(x.p<left&&d>=left)lo=max(lo,d+1);
                if(d>right&&x.p<=right)hi=min(hi,x.p-1);
            }
            if(lo>hi)continue;
            auto [value,next]=fit(a,lo,hi,false);
            auto& current=lane[a];
            if(next.empty())continue;
            next.insert(next.end(),current.begin(),current.end());
            sort(next.begin(),next.end(),[](Slot x,Slot y){return x.p<y.p;});
            setLane(a,move(next));
        }
        int after=0;for(int a:cells)after+=laneWeight(a);
        if(after>initial){
            ++slabAccepted;slabGain+=after-initial;slabCleared+=removed;
            return true;
        }
        for(int a:cells)setLane(a,{});
        for(size_t i=0;i<cells.size();++i)setLane(cells[i],move(old[i]));
        return false;
    }

    bool proposeGate(int v,Rng& rng){
        ++diag.tried;
        if(children[v].empty() || lane[v].empty() || subLeaves[v].empty())return false;
        const int k=rng.index(lane[v].size());
        const Slot gate=lane[v][k];
        const int e=crop[gate.id].end;
        const auto& desc=subLeaves[v];
        vector<int> samples, leaves;
        const int limit=min(8,int(desc.size()));
        if(int(desc.size())<=limit)samples=desc;
        else while(int(samples.size())<limit) {
            int u=desc[rng.index(desc.size())];
            if(find(samples.begin(),samples.end(),u)==samples.end())samples.push_back(u);
        }
        const auto vacancy=[&](int u){
            int free=e-gate.p+1;
            for(auto x:lane[u])
                free-=max(0,min(e,crop[x.id].end)-max(gate.p,x.p)+1);
            return free;
        };
        vector<pair<int,int>> scored;
        for(int u:samples)scored.emplace_back(-vacancy(u),u);
        sort(scored.begin(),scored.end());
        for(int j=0;j<min(4,int(scored.size()));++j)leaves.push_back(scored[j].second);
        if constexpr(AHC023_GATE_POLICY>=3)return tryBatch(v,k,leaves,AHC023_GATE_POLICY==4);
        else return tryGate(v,k,leaves);
    }
};

// Exact two-phase check on the real graph, not just paths in the chosen tree.
// All current-month planting targets can be visited in reverse BFS-tree order.
// Harvest opens due cells monotonically, so one BFS traverses all due cells.
bool exact_valid(int root,int t,const vector<Crop>& crop,const vector<vector<int>>& adj,
                 const vector<Task>& ans){
    const int n=adj.size();
    vector<vector<Task>> starts(t+1),ends(t+1);
    vector<char> used(crop.size()),reach(n);
    vector<int> occ(n,-1),q(n);
    for(auto x:ans){
        if(x.crop<0||x.crop>=int(crop.size())||x.cell<0||x.cell>=n||
           x.start<1||x.start>crop[x.crop].start||used[x.crop])return false;
        used[x.crop]=true;
        starts[x.start].push_back(x);ends[crop[x.crop].end].push_back(x);
    }
    auto visit=[&](int day,bool harvest){
        fill(reach.begin(),reach.end(),0);
        const auto pass=[&](int v){
            return occ[v]<0 || (harvest && crop[occ[v]].end==day);
        };
        if(!pass(root))return;
        int sz=1;q[0]=root;reach[root]=1;
        for(int i=0;i<sz;++i)for(int v:adj[q[i]])
            if(!reach[v]&&pass(v)){reach[v]=1;q[sz++]=v;}
    };
    for(int d=1;d<=t;++d){
        visit(d,false);
        for(auto x:starts[d]){
            if(!reach[x.cell]||occ[x.cell]>=0)return false;
            occ[x.cell]=x.crop;
        }
        visit(d,true);
        for(auto x:ends[d]){
            if(!reach[x.cell]||occ[x.cell]!=x.crop)return false;
            occ[x.cell]=-1;
        }
    }
    return true;
}

// Real-grid append-only complementary pass. The two daily access graphs are distinct.
class PhaseAccess {
    const vector<Crop>& crops;
    const vector<vector<int>>& graph;
    int root, n, t;
    vector<vector<unsigned char>> blocked[2], demand[2];
    vector<vector<unsigned char>> unsafe[2], live[2];
    vector<vector<pair<int,vector<int>>>> types;
    uint8_t firstWitType[LAST+2][LAST+2]{};
    vector<vector<Slot>> lanes;
    vector<unsigned char> used;
    vector<int> seen, low;
    vector<array<uint16_t,4>> links;
    vector<uint8_t> deg;
    auto linksFrom(int v)const {
        std::span<const uint16_t> a(links[v].data(), deg[v]);
        return a;
    }
    int stamp=0;
    vector<int> typeGroup,typeIndex;
    vector<vector<uint64_t>> cropFlags;
    vector<int> freeCount;
    void indexCropMask() {
        if constexpr(!A23_CROPMASK)return;
        typeGroup.resize(crops.size());typeIndex.resize(crops.size());
        for(auto& q:types)for(auto& [date,g]:q){
             const int h=cropFlags.size(),cnt=g.size();
             cropFlags.emplace_back((cnt+63)/64,~uint64_t(0));
             if(cnt%64)cropFlags.back().back()>>=64-cnt%64;
             freeCount.push_back(cnt);
             for(int i=0;i<cnt;++i){typeGroup[g[i]]=h;typeIndex[g[i]]=i;}
        }
    }
    void flipUsed(int id,int set){
        if constexpr(A23_CROPMASK){
            auto& word=cropFlags[typeGroup[id]][typeIndex[id]/64];
            const uint64_t bit=uint64_t(1)<<(typeIndex[id]%64);
            assert(bool(word&bit)==bool(set));
            word^=bit; freeCount[typeGroup[id]]+=set?-1:1;
        }
    }
    int bestUnused(const vector<int>& g,int forbid=-1) const {
        if constexpr(!A23_CROPMASK){
            auto it=find_if(g.begin(),g.end(),[&](int z){return z!=forbid&&!used[z];});
            return it==g.end()?-1:*it;
        }else{
            const int k=typeGroup[g[0]];
            if(!freeCount[k])return -1;
            const auto& mask=cropFlags[k];
            const int f=forbid>=0&&typeGroup[forbid]==k?typeIndex[forbid]:-1;
            for(int j=0;j<int(mask.size());++j){
                 uint64_t x=mask[j];
                 if(f>=0&&f/64==j)x&=~(uint64_t(1)<<(f%64));
                 if(x)return g[64*j+std::countr_zero(x)];
            }
            return -1;
        }
    }
    void initializeTypeIndex() {
        vector<vector<vector<int>>> groups(t+1,vector<vector<int>>(t+1));
        for(int i=0;i<int(crops.size());++i)groups[crops[i].end][crops[i].start].push_back(i);
        for(int e=1;e<=t;++e)for(int s=1;s<e;++s)if(!groups[e][s].empty())
            types[e].emplace_back(s,move(groups[e][s]));
        for(int e=1;e<=t;++e){
            int k=0;
            for(int s=1;s<=t+1;++s){
                while(k<int(types[e].size())&&types[e][k].first<s)++k;
                firstWitType[e][s]=k;
            }
        }

    }
    int dfs(int v,int parent, const vector<unsigned char>& wall,const vector<unsigned char>& targets,
            vector<unsigned char>& reach,vector<unsigned char>& bad) {
        seen[v]=low[v]=++stamp;reach[v]=1;
        int count=targets[v];bad[v]=targets[v];
        for(int it=0, cnt=A23_FLAT?deg[v]:graph[v].size();it<cnt;++it){
            int u=A23_FLAT?links[v][it]:graph[v][it];
            if(u==parent||wall[u])continue;
            if(seen[u]){low[v]=min(low[v],seen[u]);continue;}
            const int z=dfs(u,v,wall,targets,reach,bad);
            low[v]=min(low[v],low[u]);count+=z;
            if(low[u]>=seen[v]&&z>0)bad[v]=1;
        }
        return count;
    }
    void phase(int k,int d) {
        auto& reach=live[k][d];auto& bad=unsafe[k][d];
        fill(reach.begin(),reach.end(),0);fill(bad.begin(),bad.end(),0);
        fill(seen.begin(),seen.end(),0);stamp=0;
        if(!blocked[k][d][root])dfs(root,-1,blocked[k][d],demand[k][d],reach,bad);
    }
    array<int,2> dfs2(int v,int parent,const vector<unsigned char>& wall,
                      const vector<unsigned char>& a,const vector<unsigned char>& b,
                      vector<unsigned char>& reach,vector<unsigned char>& ka,vector<unsigned char>& kb) {
        seen[v]=low[v]=++stamp;reach[v]=1;
        int c=a[v], d=b[v];
        ka[v]=c;kb[v]=d;
        for(int it=0, cnt=A23_FLAT?deg[v]:graph[v].size();it<cnt;++it){
            int u=A23_FLAT?links[v][it]:graph[v][it];
            if(u==parent||wall[u])continue;
            if(seen[u]){low[v]=min(low[v],seen[u]);continue;}
            const auto z=dfs2(u,v,wall,a,b,reach,ka,kb);
            low[v]=min(low[v],low[u]);c+=z[0];d+=z[1];
            if(low[u]>=seen[v]){ka[v]|=z[0]>0;kb[v]|=z[1]>0;}
        }
        return {c,d};
    }
    void phasePair(int d){
        auto& reach=live[1][d];auto& a=unsafe[1][d];auto& b=unsafe[0][d+1];
        fill(reach.begin(),reach.end(),0);fill(a.begin(),a.end(),0);fill(b.begin(),b.end(),0);
        fill(seen.begin(),seen.end(),0);stamp=0;
        if(!blocked[1][d][root])dfs2(root,-1,blocked[1][d],demand[1][d],demand[0][d+1],reach,a,b);
        copy(reach.begin(),reach.end(),live[0][d+1].begin());
    }
    void phaseRange(int l,int r) {
        if constexpr(A23_SHARE){
            if(l==1)phase(0,1);
            for(int d=max(1,l-1);d<=min(t-1,r);++d)phasePair(d);
            if(r==t)phase(1,t);
        }else for(int d=l;d<=r;++d){phase(0,d);phase(1,d);}
    }

    void paint(int v,Slot x,int set) {
        const int end=crops[x.id].end;
        assert(used[x.id]!=set);
        flipUsed(x.id,set);
        used[x.id]=set;
        recordPathLayer(v,x,set);
        for(int d=x.p+1;d<=end;++d){assert(blocked[0][d][v]!=set);blocked[0][d][v]=set;}
        for(int d=x.p;d<end;++d){assert(blocked[1][d][v]!=set);blocked[1][d][v]=set;}
        demand[0][x.p][v]=demand[1][end][v]=set;
    }
public:
    PhaseAccess(int t,int root,const vector<Crop>& crop,const vector<vector<int>>& graph,const vector<Task>& tasks)
        :crops(crop),graph(graph),root(root),n(graph.size()),t(t),
         types(t+1),lanes(n),used(crop.size()),seen(n),low(n) {
        for(int k=0;k<2;++k){
            blocked[k].assign(t+1,vector<unsigned char>(n));
            demand[k]=unsafe[k]=live[k]=blocked[k];
        }
        initializeTypeIndex();
        indexCropMask();
        if constexpr(A23_FLAT){
            links.resize(n);deg.resize(n);
            for(int i=0;i<n;++i){assert(graph[i].size()<=4);deg[i]=graph[i].size();copy(graph[i].begin(),graph[i].end(),links[i].begin());}
        }
        for(auto a:tasks){lanes[a.cell].push_back({a.crop,a.start});paint(a.cell,{a.crop,a.start},1);}
        phaseRange(1,t);
    }

    pair<int,vector<Slot>> proposal(int v,int lo=1,int hi=LAST,int forbid=-1) {
        hi=min(hi,t);
        int latest[LAST+1]{}, dp[LAST+1]{}, take[LAST+1], at[LAST+1], occ[LAST+1]{};
        for(auto x:lanes[v])fill(occ+x.p,occ+crops[x.id].end+1,1);
        int firstAllowed=1,lastPlant=0,lastHarvest=0;
        for(int d=1;d<=t;++d){
            // A new crop cannot overlap planting or harvesting on its own cell.
            if(occ[d])firstAllowed=d+1;
            if(!occ[d]&&live[0][d][v])latest[d]=d;
            else latest[d]=latest[d-1];
        }
        firstAllowed=lo;
        for(int e=1;e<=hi;++e){
            dp[e]=dp[e-1];take[e]=-1;
            if(occ[e])firstAllowed=max(firstAllowed,e+1);
            if(unsafe[0][e][v])lastPlant=e;
            int need=max({firstAllowed,lastPlant,lastHarvest+1});
            if(!occ[e]&&live[1][e][v]&&latest[e-1]>=need){
                for(auto& [s,g]:types[e]){
                    int p=latest[s];
                    if(p<need)continue;
                    int a=dp[p-1]+e-s+1;
                    if(a<=dp[e])continue;
                    int id=bestUnused(g,forbid);
                    if(id>=0)dp[e]=a,take[e]=id,at[e]=p;
                }
            }
            if(unsafe[1][e][v])lastHarvest=e;
        }
        vector<Slot> picked;
        for(int e=hi;e>=1;){
            if(take[e]<0){--e;continue;}
            picked.push_back({take[e],at[e]});e=at[e]-1;
        }
        return {dp[hi],move(picked)};
    }
    void apply(int v,const vector<Slot>& chosen, vector<Task>& answer) {
        for(auto x:chosen){
            paint(v,x,1);lanes[v].push_back(x);answer.push_back({x.id,v,x.p});
        }
        // Same lane's new closed intervals are disjoint.
        if constexpr(A23_DIRTY)recalcNew(chosen);
        else for(auto x:chosen)phaseRange(x.p,crops[x.id].end);
    }
    vector<Task> tasks() const {
        vector<Task> out;
        for(int v=0;v<n;++v)for(auto x:lanes[v])out.push_back({x.id,v,x.p});
        return out;
    }
    int repack(int v){
        auto old=move(lanes[v]);lanes[v].clear();
        if(old.empty())return 0;
        int score=0;
        vector<int> months;
        for(auto x:old){
            score+=crops[x.id].end-crops[x.id].start+1;
            paint(v,x,0);
            for(int d=x.p;d<=crops[x.id].end;++d)months.push_back(d);
        }
        vector<vector<unsigned char>> open[2],cut[2];
        for(int k=0;k<2;++k){
            open[k].resize(months.size());cut[k].resize(months.size());
            for(int i=0;i<int(months.size());++i){
                int d=months[i];
                open[k][i]=live[k][d];cut[k][i]=unsafe[k][d];
                if constexpr(!A23_SHARE)phase(k,d);
            }
        }
        if constexpr(A23_SHARE){if constexpr(A23_DIRTY)recalcNew(old);else for(auto x:old)phaseRange(x.p,crops[x.id].end);}
        auto [now,schedule]=proposal(v);
        if(now>score){
            vector<Task> sink;
            apply(v,schedule,sink);
            return now-score;
        }
        for(auto x:old)paint(v,x,1);
        lanes[v]=move(old);
        for(int k=0;k<2;++k)for(int i=0;i<int(months.size());++i){
            int d=months[i];
            open[k][i].swap(live[k][d]);cut[k][i].swap(unsafe[k][d]);
        }
        return 0;
    }
    // Test hook: predictor for one concrete planting date on a fixed outside.
    bool singleAllowed(int v,int id,int p)const{
        const int end=crops[id].end;
        if(!live[0][p][v]||!live[1][end][v]||used[id]||p>crops[id].start||p<1)return false;
        for(auto x:lanes[v])if(x.p<=end&&crops[x.id].end>=p)return false;
        for(int d=p+1;d<=end;++d)if(unsafe[0][d][v])return false;
        for(int d=p;d<end;++d)if(unsafe[1][d][v])return false;
        return true;
    }

    int releaseAccepted=0,releaseTried=0,positive=0,pairAccepted=0,relocated=0;
    int candidatesSeen=0,maskCells=0,tryCells=0,actualNet=0,archiveGain=0,lostValue=0,endpointCommon=0,endpointAlready=0;
    struct Cross {int id,cell,p,area,quick,daycount;};
    struct Edit {int cell;Slot slot;int eraseAt;};

    vector<Cross> blockers(bool useShape) {
        vector<Cross> props;
        vector<int> pointer(crops.size(),-1);
        vector<array<int,400>> owner(t+1);
        for(auto& row:owner)row.fill(-1);
        for(int cell=0;cell<n;++cell)for(auto x:lanes[cell]){
            pointer[x.id]=int(props.size());
            props.push_back({x.id,cell,x.p,0,0,0});
            for(int d=x.p;d<crops[x.id].end;++d)owner[d][cell]=pointer[x.id];
        }
        array<int,LAST+1> needStart{},needEnd{};
        for(int i=0;i<int(crops.size());++i)if(!used[i])
            ++needStart[crops[i].start],++needEnd[crops[i].end];
        for(int d=1;d<t;++d){
            const auto& reach=live[1][d];
            const auto& wall=blocked[1][d];
            int comp[400],count[400],q[400],cnt=0;
            fill_n(comp,n,-1);
            for(int u=0;u<n;++u)if(!wall[u]&&!reach[u]&&comp[u]<0){
                int tail=1;q[0]=u;comp[u]=cnt;
                for(int i=0;i<tail;++i)for(int v:graph[q[i]])
                    if(!wall[v]&&!reach[v]&&comp[v]<0)comp[v]=cnt,q[tail++]=v;
                count[cnt++]=tail;
            }
            if(!cnt)continue;
            for(int v=0;v<n;++v)if(owner[d][v]>=0){
                bool entry=v==root;
                int neigh[4],np=0,gain=0,work=0;
                for(int u:graph[v]){
                    entry|=bool(reach[u]);
                    const int c=comp[u];
                    if(c<0||find(neigh,neigh+np,c)!=neigh+np)continue;
                    neigh[np++]=c;gain+=count[c];
                    work+=min(8,count[c]);
                }
                if(!entry||gain==0)continue;
                auto& p=props[owner[d][v]];p.area+=gain;++p.daycount;
                // Rank from opportunity only. True joint feasibility will be
                // measured after removal, using explicit unused intervals.
                const int toNext=needStart[min(t,d+1)],toEnd=needEnd[d];
                p.quick+=work*(8+min(8,toNext)+min(8,toEnd));
            }
        }
        if(useShape)erase_if(props,[](auto p){return p.area==0;});
        return props;
    }
    Slot removeAt(int v,int i,vector<Edit>& undo) {
        auto& a=lanes[v];assert(i>=0&&i<int(a.size()));
        const auto x=a[i];
        a.erase(a.begin()+i);
        paint(v,x,0);undo.push_back({v,x,i});
        return x;
    }
    void deposit(int v,Slot x,vector<Edit>& undo) {
        paint(v,x,1);lanes[v].push_back(x);undo.push_back({v,x,-1});
    }
    void undoAll(const vector<Edit>& undo) {
        Mask changed{};
        for(auto it=undo.rbegin();it!=undo.rend();++it){
            auto e=*it;auto& a=lanes[e.cell];
            if(e.eraseAt<0){
                assert(!a.empty()&&a.back().id==e.slot.id);
                a.pop_back();paint(e.cell,e.slot,0);
            }else{
                paint(e.cell,e.slot,1);
                assert(e.eraseAt<=int(a.size()));
                a.insert(a.begin()+e.eraseAt,e.slot);
            }
            for(int d=e.slot.p;d<=crops[e.slot.id].end;++d)changed.set(d);
        }
        dirty(changed);
    }
    void dirty(Mask changed) {
        int d=1;
        while(d<=t){
            while(d<=t&&!changed.has(d))++d;
            if(d>t)break;
            const int lo=d;
            while(d<=t&&changed.has(d))++d;
            phaseRange(lo,d-1);
        }
    }
    int reward(int id)const{return crops[id].end-crops[id].start+1;}
    void recalcNew(const vector<Slot>& adding) {
        Mask bits{};
        for(auto x:adding)for(int d=x.p;d<=crops[x.id].end;++d)bits.set(d);
        dirty(bits);
    }
    int bestDate(int v,int id,int low=1) const {
        const auto x=crops[id];
        if(used[id]||!live[1][x.end][v])return 0;
        int minp=low;
        for(auto a:lanes[v]){
            const int last=crops[a.id].end;
            if(a.p<=x.end && last>=minp)minp=last+1;
        }
        // Once a work would be cut at intermediate phase, the new planting
        // must be after that phase, or in it if it is a planting phase.
        for(int d=x.end;d>minp;--d)if(unsafe[0][d][v]){minp=d;break;}
        for(int d=x.end-1;d>=minp;--d)if(unsafe[1][d][v]){minp=d+1;break;}
        for(int d=x.start;d>=minp;--d)if(live[0][d][v])return d;
        return 0;
    }
    using Plan=pair<int,vector<Slot>>;
    struct GainTrace {int loss=0,gross=0,rescue=0,open=0,fit=0,tests=0,actual=0;};
    GainTrace releaseOne(Cross x,Rng& rng,int style,int depth,int limit,bool forceReject=false) {
        GainTrace time;
        if(!used[x.id])return time;
        auto& current=lanes[x.cell];
        const auto i=find_if(current.begin(),current.end(),[&](Slot s){return s.id==x.id;});
        if(i==current.end())return time;
        const int p=i->p,end=crops[x.id].end;
        array<bitset<400>,LAST> old{};
        for(int d=p;d<end;++d)for(int v=0;v<n;++v)if(live[1][d][v])old[d].set(v);
        vector<Edit> undo;undo.reserve(48);
        removeAt(x.cell,int(i-current.begin()),undo);
        time.loss=reward(x.id);
        phaseRange(p,end);
        // Reach additions are not attributed to crop capacity. A lane enters
        // the structural candidate set from this signal; actual compatible
        // unused harvest/plant combinations are ranked independently by DP.
        vector<pair<int,int>> pick;int count[400]{};
        for(int d=p;d<end;++d)for(int v=0;v<n;++v)if(live[1][d][v]&&!old[d].test(v))
            ++count[v],++time.open;
        for(int v=0;v<n;++v)if(v!=x.cell&&(count[v]>=2||((style&4)&&count[v]>=1)))
            pick.emplace_back(-count[v],v);
        sort(pick.begin(),pick.end());
        if(style&1)for(int k=int(pick.size())-1;k>0;--k)swap(pick[k],pick[rng.index(k+1)]);
        if(int(pick.size())>limit)pick.resize(limit);
        for(int v:graph[x.cell])if(none_of(pick.begin(),pick.end(),[&](auto kv){return kv.second==v;}))pick.emplace_back(1,v);
        if(style&2){
            // Do not invest a whole lane on a tiny early gain if this would
            // prevent rescuing the original high-value crop.
            int cell=-1,best=INT_MAX,day=0;
            for(int v=0;v<n;++v)if(v!=x.cell){
                const int z=bestDate(v,x.id,p);
                if(z>0){
                    int range=int(graph[v].size())*4+int(lanes[v].size());
                    if(range<best)best=range,cell=v,day=z;
                }
            }
            if(cell>=0){
                const Slot a{x.id,day};
                deposit(cell,a,undo);recalcNew({a});time.rescue=reward(x.id);
            }
        }
        for(int k=0;k<depth&&!pick.empty();++k){
            int bv=-1;Plan best{};
            for(int u=0;u<int(pick.size());++u){
                auto cand=proposal(pick[u].second,max(1,p-1),min(t,end+2),x.id);
                ++time.tests;
                if(cand.first>0&&k==0)++time.fit;
                if(cand.first>best.first)best=move(cand),bv=u;
            }
            if(bv<0)break;
            const int v=pick[bv].second;
            pick.erase(pick.begin()+bv);
            for(auto a:best.second)deposit(v,a,undo);
            recalcNew(best.second);
            time.gross+=best.first;
        }
        // Rescue order is a separate arm. In addition to restoring the old
        // job on its lane, look elsewhere before repairing the vacated lane.
        if(!used[x.id]&&!(style&8)){
            int v=-1,day=0;
            for(int i2=0;i2<n;++i2){
                const int w=(i2+x.cell+1)%n;
                if(w==x.cell)continue;
                if(int q=bestDate(w,x.id);q>0){v=w;day=q;break;}
            }
            if(v>=0){
                const Slot a{x.id,day};
                deposit(v,a,undo);recalcNew({a});time.rescue=reward(x.id);
            }
        }
        auto repair=proposal(x.cell,max(1,p-2),min(t,end+3));
        for(auto a:repair.second)deposit(x.cell,a,undo);
        recalcNew(repair.second);
        time.gross+=repair.first;
        time.actual=time.gross+time.rescue-time.loss;
        if(forceReject||time.actual<=0){undoAll(undo);return time;}
        ++releaseAccepted;lostValue+=time.loss;archiveGain+=time.gross;relocated+=time.rescue!=0;actualNet+=time.actual;
        return time;
    }
    void suggestRelease(Clock::time_point stop,int style,int depth,int limit,int fixed=0) {
        Rng rng;int round=0,since=0;vector<Cross> p;
        for(int k=0;fixed?k<fixed:Clock::now()<stop;++k){
            if(p.empty()||since>=(A23_GATE_RANK>=4?12:3)||k%(A23_GATE_RANK>=4?84:16)==0){
                p=blockers(A23_GATE_RANK!=0&&A23_GATE_RANK<4);
                if constexpr(A23_GATE_RANK>=4){
                    auto [real,base]=rankDoor(p, A23_TYPES);
                    endpointCommon+=real;endpointAlready+=base;
                    erase_if(p,[](auto x){return x.quick<=0;});
                }
                if(p.empty())break;
                candidatesSeen+=p.size();since=0;round=0;
                if constexpr(A23_GATE_RANK==0){
                    for(int j=int(p.size())-1;j>0;--j)swap(p[j],p[rng.index(j+1)]);
                }else sort(p.begin(),p.end(),[&](const auto& a,const auto& b){
                    const auto key=[&](const Cross& z){
                        if constexpr(A23_GATE_RANK>=4)return int64_t(z.quick)*100/(4+reward(z.id))+min(4,z.daycount);
                        if constexpr(A23_GATE_RANK==1)return int64_t(z.area)*100/(8+reward(z.id));
                        else return int64_t(z.quick)*100/(6+reward(z.id))+z.daycount*50-(z.p>crops[z.id].start?1:0);
                    };
                    return pair{key(a),-a.id}>pair{key(b),-b.id};
                });
            }
            if(round>=int(p.size())){p.clear();continue;}
            auto task=p[round++];
            if(!used[task.id])continue;
            auto z=releaseOne(task,rng,style,depth,limit);
            ++releaseTried;positive+=z.actual>0;
            maskCells+=z.open;tryCells+=z.fit;since+=z.actual>0;
        }
    }

    int pathTrials=0,pathFit=0,pathKept=0,pathRescue=0,pathGain=0,pathDoor=0,pathDoorKept=0;
    vector<array<int,400>> sid;
    vector<int> laneOf;
    struct Eviction {int price[400],prev[400];};
    void recordPathLayer(int v,Slot x,int set) {
        if constexpr(A23_ARM>=2 || A23_FX_CHANGE>0){
            if(sid.empty())return;
            const int last=crops[x.id].end;
            laneOf[x.id]=set?v:-1;
            for(int d=x.p;d<last;++d)sid[d][v]=set?x.id:-1;
        }
    }
    Eviction doorPrice(int d,int cap,int forbid=-1,int paid=-1) const {
        Eviction z;fill_n(z.price,n,INT_MAX);fill_n(z.prev,n,-1);
        if(root==forbid)return z;
        const auto& occ=sid[d];
        auto weight=[&](int u){
            const int id=occ[u];
            return id>=0&&id!=paid?reward(id):0;
        };
        using Q=pair<int,int>;
        vector<Q> store;store.reserve(450);
        priority_queue<Q,vector<Q>,greater<Q>> q(greater<Q>{},move(store));
        z.price[root]=weight(root);q.emplace(z.price[root],root);
        while(!q.empty()){
            auto [a,v]=q.top();q.pop();
            if(z.price[v]!=a)continue;
            for(int u:graph[v]){
                if(u==forbid)continue;
                const int nd=a+weight(u);
                if(nd<z.price[u]&&nd<=cap){z.price[u]=nd;z.prev[u]=v;q.emplace(nd,u);}
            }
        }
        return z;
    }
    bool getEvict(Eviction const& a,int d,int v,vector<int>& x)const{
        if(a.price[v]==INT_MAX)return false;
        for(;v>=0;v=a.prev[v]) {
            const int id=sid[d][v];
            if(id>=0&&find(x.begin(),x.end(),id)==x.end())x.push_back(id);
        }
        return true;
    }
    int dropId(int id,vector<Edit>& h,Mask& bits) {
        if(id<0||laneOf[id]<0)return 0;
        const int c=laneOf[id];
        auto& a=lanes[c];
        const auto i=find_if(a.begin(),a.end(),[&](auto x){return x.id==id;});
        assert(i!=a.end());
        for(int d=i->p;d<=crops[id].end;++d)bits.set(d);
        removeAt(c,int(i-a.begin()),h);
        return reward(id);
    }
    // If occupying v cuts one day of work, try preserving that work via a
    // second, geometrically independent door.  Removing v from the route
    // during pricing is essential; old reach happily went through it.
    int extraDoor(int v,int id,vector<Edit>& undo,int cap,int rounds) {
        int spent=0;
        const auto [s,e]=crops[id];
        for(int k=0;k<rounds;++k){
            int state=-1,mode=-1,day=0;
            for(int d=s;d<e&&day==0;++d){
                if(unsafe[1][d][v])day=d,state=d,mode=1;
                else if(unsafe[0][d+1][v])day=d+1,state=d,mode=0;
            }
            if(state<0)break;
            // Work in v itself cannot be rescued by a second door.
            if(demand[mode][day][v])break;
            int q[400],len=0;bool reach[400]{};
            const auto& occ=sid[state];
            if(root!=v&&occ[root]<0){q[len++]=root;reach[root]=true;}
            for(int i=0;i<len;++i)for(int w:graph[q[i]])
                if(w!=v&&!reach[w]&&occ[w]<0)q[len++]=w,reach[w]=true;
            const auto alt=doorPrice(state,cap-spent,v);
            vector<int> drop;
            for(int w=0;w<n;++w)if(demand[mode][day][w]&&!reach[w]){
                if(!getEvict(alt,state,w,drop))return spent;
            }
            if(drop.empty()||drop.size()>3)break;
            int loss=0;for(int u:drop)loss+=reward(u);
            if(spent+loss>cap)break;
            Mask changed{};
            for(int u:drop)spent+=dropId(u,undo,changed);
            ++pathDoor;
            dirty(changed);
        }
        return spent;
    }
    struct PathChoice {int v,cost,cuts;};
    int targetOne(int id,int depth,int mode,Rng& rng,bool forceReject=false) {
        const auto [s,e]=crops[id];if(used[id])return 0;
        const int cost=reward(id),f=mode&2?max(1,s-2):s;
        const int limit=cost+(mode&4?15:6);
        const auto reachP=doorPrice(f-1,limit),reachH=doorPrice(e,limit);
        vector<PathChoice> targets;
        targets.reserve(n);
        for(int v=0;v<n;++v)if(v!=root&&reachP.price[v]!=INT_MAX&&reachH.price[v]!=INT_MAX){
            int sum=0,overlap=0,cuts=0;
            for(auto x:lanes[v])if(x.p<=e&&crops[x.id].end>=f){sum+=reward(x.id);++overlap;}
            if(sum>limit||overlap>=4)continue;
            for(int d=s;d<e;++d)cuts+=bool(unsafe[1][d][v])+bool(unsafe[0][d+1][v]);
            if(cuts>(mode&1?5:2))continue;
            int price=max({sum,reachP.price[v],reachH.price[v]})*5+cuts*6+overlap*2;
            targets.push_back({v,price,cuts});
        }
        if(targets.empty())return 0;
        sort(targets.begin(),targets.end(),[](auto a,auto b){return pair(a.cost,a.v)<pair(b.cost,b.v);});
        if(mode&8)for(int j=0;j<min<int>(targets.size(),depth);++j)swap(targets[j],targets[rng.index(min<int>(targets.size(),12))]);
        for(int j=0;j<min<int>(depth,targets.size());++j){
            const int w=targets[j].v;
            vector<int> required;
            if(!getEvict(reachP,f-1,w,required)||!getEvict(reachH,e,w,required))continue;
            for(auto x:lanes[w])if(x.p<=e&&crops[x.id].end>=f)
                if(find(required.begin(),required.end(),x.id)==required.end())required.push_back(x.id);
            if(required.size()>4)continue;
            int paid=0;
            for(int u:required)paid+=reward(u);
            if(paid>limit)continue;
            vector<Edit> undo;Mask changed{};vector<int> origins;
            for(int u:required){origins.push_back(laneOf[u]);dropId(u,undo,changed);}
            dirty(changed);
            int p=bestDate(w,id,f),door=0;
            if(!p&&(mode&1)){
                door=extraDoor(w,id,undo,limit-paid,2);
                for(auto h:undo)if(h.eraseAt>=0&&find(required.begin(),required.end(),h.slot.id)==required.end()){
                    required.push_back(h.slot.id);
                    origins.push_back(h.cell);
                }
                paid+=door;p=bestDate(w,id,f);
            }
            if(!p){undoAll(undo);continue;}
            ++pathFit;
            deposit(w,{id,p},undo);recalcNew({{id,p}});
            int earned=cost,rescued=0;
            vector<int> ordered(required.size());iota(ordered.begin(),ordered.end(),0);
            sort(ordered.begin(),ordered.end(),[&](int a,int b){return reward(required[a])>reward(required[b]);});
            for(int u:ordered){
                int r=required[u],o=origins[u];
                int v=-1,b=0;
                // Distinct shape goal: preserve original crop work at a
                // different vertex rather than rewarding an empty region.
                for(int z:graph[o])if(z!=o)if(int q=bestDate(z,r);q){v=z;b=q;break;}
                if(v<0)for(int i=0;i<n;++i){
                    int z=(o+i+1)%n;if(z==o)continue;
                    if(int q=bestDate(z,r);q){v=z;b=q;break;}
                }
                if(v>=0){deposit(v,{r,b},undo);recalcNew({{r,b}});earned+=reward(r);++rescued;}
            }
            if(mode&16)for(int o:origins){
                if(o==w)continue;
                auto plan=proposal(o,f,min(t,e+3));
                for(auto a:plan.second)deposit(o,a,undo);
                recalcNew(plan.second);earned+=plan.first;
            }
            const int gain=earned-paid;
            if(gain>0&&!forceReject){
                ++pathKept;pathRescue+=rescued;pathGain+=gain;pathDoorKept+=door!=0;actualNet+=gain;return gain;
            }
            undoAll(undo);
        }
        return 0;
    }
    void suggestPath(Clock::time_point stop,int style,int ground,int fixed=0) {
        sid.resize(t+1);for(auto& b:sid)b.fill(-1);laneOf.assign(crops.size(),-1);
        for(int c=0;c<n;++c)for(auto x:lanes[c])recordPathLayer(c,x,1);
        vector<int> list(crops.size());iota(list.begin(),list.end(),0);
        sort(list.begin(),list.end(),[&](int a,int b){return pair(-reward(a),a)<pair(-reward(b),b);});
        Rng rng;vector<int> avail;int bias=0;
        for(int j=0;fixed?j<fixed:Clock::now()<stop;++j){
            if(j%24==0||avail.empty()){
                avail.clear();
                for(int x:list)if(!used[x])avail.push_back(x);
                if(avail.empty())break;
            }
            int window=min<int>(avail.size(),j%4?620:2200);
            int id=avail[rng.index(window)];if(used[id])continue;
            ++pathTrials;
            if(targetOne(id,ground,style,rng)==0)++bias;
        }
    }

    std::pair<int,int> rankDoor(vector<Cross>& proposals,int maxTypes) const {
        vector<int> num(crops.size(),-1);
        vector<int> pref(crops.size());
        vector<int> full(crops.size());
        vector<int> costWeight(crops.size());
        for(int i=0;i<int(proposals.size());++i)num[proposals[i].id]=i;
        for(int i=0;i<int(crops.size());++i)costWeight[i]=crops[i].end-crops[i].start+1;
        vector<vector<int>> cells(t+1,vector<int>(n,-1));
        vector<Mask> fillDays(n);
        for(int v=0;v<n;++v)for(auto a:lanes[v]){
            for(int d=a.p;d<crops[a.id].end;++d)cells[d][v]=a.id;
            for(int d=a.p;d<=crops[a.id].end;++d)fillDays[v].set(d);
        }
        vector<one_gate::Atlas> idx;idx.reserve(t+1);
        for(int d=0;d<=t;++d)idx.emplace_back(graph,root,cells[d]);
        struct CropType{int a,b,count,rank;};
        vector<CropType> types;
        for(int e=2;e<=t;++e)for(auto& [s,g]:this->types[e]){
            int w=0;
            if constexpr(A23_CROPMASK)w=freeCount[typeGroup[g[0]]];
            else for(auto q:g)w+=!used[q];
            if(w)types.push_back({s,e,w,0});
        }
        // Spread sampled types over dates instead of restricting to one end
        // of the season. Value is a tie-breaker, not an accessibility claim.
        Rng gen;
        for(auto& g:types)g.rank=(g.b-g.a+1)*18+int(gen.index(2048));
        stable_sort(types.begin(),types.end(),[](auto a,auto b){return a.rank>b.rank;});
        if(int(types.size())>maxTypes)types.resize(maxTypes);
        vector<int> score(proposals.size());
        vector<int> count(proposals.size());
        int endpointAny=0,real=0;
        vector<uint64_t> events;
        for(auto [s,e,c,z]:types){
            Mask needed{};
            for(int d=s;d<=e;++d)needed.set(d);
            auto const& pre=idx[s-1];auto const& post=idx[e];
            for(int v=0;v<n;++v)if(v!=root){
                int ps=pre.group[v],qs=post.group[v];
                if(ps==1||qs==1)continue;
                if(ps>0&&pre.ids[ps].empty())continue;
                if(qs>0&&post.ids[qs].empty())continue;
                const bool overlap=(fillDays[v].a&needed.a)||(fillDays[v].b&needed.b);
                int who=-1;
                if(overlap){
                    for(auto a:lanes[v])if(a.p<=e&&crops[a.id].end>=s){
                        if(who>=0){who=-2;break;}
                        who=a.id;
                    }
                    assert(who!=-1);
                }
                if(who==-2)continue;
                if(!ps&&!qs&&!overlap){++endpointAny;continue;}
                auto candidate=[&](int g) {
                    const int j=num[g];if(j<0)return;
                    ++real;++count[j];
                    const int len=e-s+1;
                    // Existing crop value must be subtracted by the rollout,
                    // not by counting a newly accessible empty cell as yield.
                    score[j]+=min(28,len)*min(3,c);
                    if(ps&&qs)score[j]+=min(14,len/2);
                    if constexpr(A23_GATE_RANK==5)events.push_back((uint64_t(j*n+v)<<16)|(uint64_t(e)<<8)|s);
                };
                if(who>=0){
                    if(pre.supports(v,who)&&post.supports(v,who))candidate(who);
                }else pre.common(v,post,candidate);
            }
        }
        if constexpr(A23_GATE_RANK==5){
            sort(events.begin(),events.end());
            vector<array<int,3>> best(proposals.size());
            for(size_t k=0;k<events.size();){
                const auto key=events[k]>>16;
                size_t e=k;
                while(e<events.size()&&(events[e]>>16)==key)++e;
                int dp[LAST+1]{};
                size_t z=k;
                for(int d=1;d<=t;++d){
                    dp[d]=dp[d-1];
                    while(z<e&&int((events[z]>>8)&255)==d){
                        int l=events[z++]&255;
                        dp[d]=max(dp[d],dp[l-1]+d-l+1);
                    }
                }
                assert(z==e);
                auto& q=best[key/n];
                const int v=dp[t];
                if(v>q[0])q={v,q[0],q[1]};
                else if(v>q[1])q[2]=q[1],q[1]=v;
                else q[2]=max(q[2],v);
                k=e;
            }
            for(int i=0;i<int(proposals.size());++i)
                score[i]=best[i][0]*5+best[i][1]*4+3*best[i][2];
        }
        for(int i=0;i<int(proposals.size());++i){
            proposals[i].quick=score[i];
            // Day gate is retained in area for separately reporting release.
            proposals[i].daycount=count[i];
        }
        return {real,endpointAny};
    }

    struct Witness {
        int par[400],start[400],end[400],tour[400],cover[400];
        int posDemand[2][400]{};
        int usedSpace=0;
        void rebuild(const vector<vector<int>>& g,int root,const vector<unsigned char>& off,
                     const vector<unsigned char>* a,const vector<unsigned char>* b,uint32_t key) {
            const int n=g.size();
            int q[400],sz=1;q[0]=root;fill_n(par,n,-1);par[root]=-2;
            auto neighbors=[&](int u,auto fn) {
                const int s=g[u].size();if(!s)return;
                uint32_t mix=(key^(uint32_t(u)*1877359363u));
                mix^=mix>>15;
                const int rotate=(key?mix%s:0);
                const int dc=(key&&(mix&2))?-1:1;
                for(int i=0;i<s;++i)fn(g[u][(rotate+i*dc+s)%s]);
            };
            if(!off[root])for(int i=0;i<sz;++i)neighbors(q[i],[&](int w){
                if(par[w]<0&&w!=root&&!off[w])par[w]=q[i],q[sz++]=w;
            });
            for(int i=0;i<sz;++i)neighbors(q[i],[&](int w){
                if(par[w]<0&&w!=root)par[w]=q[i],q[sz++]=w;
            });
            assert(sz==n);usedSpace=0;
            auto path=[&](auto self,int v,int force)->void{
                start[v]=usedSpace;tour[usedSpace++]=v;
                cover[v]=force+off[v];
                posDemand[0][v]=a?(*a)[v]:0;
                posDemand[1][v]=b?(*b)[v]:0;
                for(int w:g[v])if(par[w]==v){
                    self(self,w,cover[v]);
                    posDemand[0][v]+=posDemand[0][w];
                    posDemand[1][v]+=posDemand[1][w];
                }
                end[v]=usedSpace;
            };
            path(path,root,0);assert(usedSpace==n);
        }
        void block(int v,int z) {
            for(int j=start[v];j<end[v];++j)cover[tour[j]]+=z;
        }
        void require(int v,int who,int z) {
            for(;v>=0;v=par[v]){
                posDemand[who][v]+=z;
                assert(posDemand[who][v]>=0);
            }
        }
        bool reachable(int v)const{return cover[v]==0;}
        bool canBlock(int v)const{return posDemand[0][v]==0&&posDemand[1][v]==0;}
    };
    int witnessGain=0,witnessTrials=0,witnessKept=0,witnessRefresh=0,witnessReleased=0,witnessBatches=0;
    vector<Witness> witness;
    vector<Mask> blockedWitness,neededWitness;
    void setFlag(Mask& m,int d,bool on) {
        auto& q=d<64?m.a:m.b;
        uint64_t key=uint64_t(1)<<(d<64?d:d-64);
        if(on)q|=key;else q&=~key;
    }
    bool witPass(int v,int d)const{
        if constexpr(A23_WCACHE)return !blockedWitness[v].has(d);
        else return witness[d].reachable(v);
    }
    bool witSafe(int v,int d)const{
        if constexpr(A23_WCACHE)return !neededWitness[v].has(d);
        else return witness[d].canBlock(v);
    }
    void witBlock(int v,int d,int sign){
        auto& w=witness[d];
        if constexpr(A23_WCACHE)for(int i=w.start[v];i<w.end[v];++i){
            const int u=w.tour[i],before=w.cover[u];
            w.cover[u]+=sign;
            if((before==0)!=(w.cover[u]==0))setFlag(blockedWitness[u],d,w.cover[u]!=0);
        }
        else w.block(v,sign);
    }
    void witRequire(int v,int d,int kind,int sign){
        auto& w=witness[d];
        if constexpr(A23_WCACHE)for(;v>=0;v=w.par[v]){
            const bool before=w.canBlock(v);
            w.posDemand[kind][v]+=sign;
            assert(w.posDemand[kind][v]>=0);
            if(before!=w.canBlock(v))setFlag(neededWitness[v],d,!w.canBlock(v));
        }
        else w.require(v,kind,sign);
    }
    void buildWitness(Rng& rng,int mode,int epoch){
        if(witness.empty())witness.resize(t+1);
        const unsigned z=rng.next();
        if constexpr(A23_WCACHE){blockedWitness.assign(n,{});neededWitness.assign(n,{});}
        for(int d=0;d<=t;++d) {
            const vector<unsigned char>* a=d<t?&demand[0][d+1]:nullptr;
            const vector<unsigned char>* b=d?&demand[1][d]:nullptr;
            const uint32_t key=mode&1?z+uint32_t((d+(epoch%9))/14)*7965467u:0;
            witness[d].rebuild(graph,root,blocked[1][d],a,b,key);
            if constexpr(A23_WCACHE)for(int v=0;v<n;++v){
                if(!witness[d].reachable(v))blockedWitness[v].set(d);
                if(!witness[d].canBlock(v))neededWitness[v].set(d);
            }
        }
        ++witnessRefresh;
    }
    void witnessPaint(int v,Slot x,int sign) {
        paint(v,x,sign>0);
        const int e=crops[x.id].end;
        for(int d=x.p;d<e;++d)witBlock(v,d,sign);
        witRequire(v,x.p-1,0,sign);
        witRequire(v,e,1,sign);
    }
    Plan witnessProposal(int v,int low=1,int high=LAST,int rent=0) {
        high=min(high,t);
        int anchor[LAST+1]{},dp[LAST+1]{},job[LAST+1],when[LAST+1],occ[LAST+1]{},price[LAST+1]{};
        for(auto x:lanes[v])fill(occ+x.p,occ+crops[x.id].end+1,1);
        int p=0,lo=low;
        for(int d=1;d<=high;++d){
            if(!occ[d]&&witPass(v,d-1))p=d;
            anchor[d]=p;
            const auto& snap=witness[d-1];
            const int traffic=rent?min(20,snap.end[v]-snap.start[v]-1):0;
            price[d]=price[d-1]+traffic;
        }

        int firstActual[LAST+2];
        firstActual[high+1]=high+1;
        for(int d=high;d>=1;--d)firstActual[d]=anchor[d]==d?d:firstActual[d+1];
        for(int e=1;e<=high;++e){
            dp[e]=dp[e-1];job[e]=-1;
            if(occ[e])lo=max(lo,e+1);
            if(!witSafe(v,e-1))lo=max(lo,e);
            if(e<=lo||!witPass(v,e))continue;
            const auto& row=types[e];
            for(int k=firstWitType[e][firstActual[lo]];k<int(row.size());++k){
                const auto& [s,g]=row[k];
                const int d=anchor[s];if(d<lo)continue;
                const int w=(e-s+1)*100-rent*(price[e]-price[d]);
                const int value=dp[d-1]+w;
                if(value<=dp[e])continue;
                int q=bestUnused(g);
                if(q>=0)dp[e]=value,job[e]=q,when[e]=d;
            }
        }
        int score=0;vector<Slot> list;
        for(int e=high;e>0;)if(job[e]<0)--e;else{
            score+=reward(job[e]);list.push_back({job[e],when[e]});e=when[e]-1;
        }
        return {score,move(list)};
    }
    int annealed=0,thermalAccepted=0,resetEpochs=0,annealUpdates=0;
    void resetPlanting(const vector<Task>& a) {
        for(auto& x:lanes)x.clear();
        std::fill(used.begin(),used.end(),0);
        if constexpr(A23_CROPMASK){cropFlags.clear();freeCount.clear();indexCropMask();}
        for(int k=0;k<2;++k)for(int d=0;d<=t;++d){
            std::fill(blocked[k][d].begin(),blocked[k][d].end(),0);
            std::fill(demand[k][d].begin(),demand[k][d].end(),0);
        }
        if(!sid.empty()){for(auto& q:sid)q.fill(-1);fill(laneOf.begin(),laneOf.end(),-1);}
        for(auto x:a){lanes[x.cell].push_back({x.crop,x.start});paint(x.cell,{x.crop,x.start},1);}
    }
    bool annealTry(int delta,double temp,Rng* rng,int from,int to) {
        if(delta>0)return true;
        if(!A23_ANNEAL||!rng||temp<=0.0)return false;
        if(delta==0){
            if(from==to&&(rng->next()&3))return false;
            ++annealed;return true;
        }
        if(A23_ANNEAL==2||delta<=-14)return false;
        const auto u=(rng->next()>>11)*0x1.0p-53;
        if(u<exp(double(delta)/temp)){++thermalAccepted;return true;}
        return false;
    }
    int virtualCalls=0,virtualSame=0,virtualSavings=0;
    // Exactly the same one-lane reoptimizer: install only the crop IDs
    // which actually change (slot order still matches the original).
    int virtualSingle(int v,int low,int high,double temp,Rng* thermal) {
        ++virtualCalls;
        int anchor[LAST+1]{},dp[LAST+1]{},job[LAST+1],when[LAST+1],occ[LAST+1]{};
        int ownBlock[LAST+1]{},ownDemand[LAST+1]{};
        int releaseAt[LAST+1];fill_n(releaseAt,LAST+1,-1);
        int loss=0,newVal=0;
        bool changed=false;
        for(auto z:lanes[v]){
            const int e=crops[z.id].end;
            if(z.p>=low&&e<=high){
                ownDemand[z.p-1]++; ownDemand[e]++;
                fill(ownBlock+z.p,ownBlock+e,1);
                releaseAt[e]=z.id;
                changed=true;loss+=reward(z.id);
            }else fill(occ+z.p,occ+e+1,1);
        }
        auto open=[&](int d){return witness[d].cover[v]==ownBlock[d];};
        auto safe=[&](int d){
            return witness[d].posDemand[0][v]+witness[d].posDemand[1][v]==ownDemand[d];
        };
        int p=0,lo=low;
        for(int d=1;d<=high;++d){
            if(!occ[d]&&open(d-1))p=d;
            anchor[d]=p;
        }

        int firstActual[LAST+2];
        firstActual[high+1]=high+1;
        for(int d=high;d>=1;--d)firstActual[d]=anchor[d]==d?d:firstActual[d+1];
        for(int e=1;e<=high;++e){
            dp[e]=dp[e-1];job[e]=-1;
            if(occ[e])lo=max(lo,e+1);
            if(!safe(e-1))lo=max(lo,e);
            if(e<=lo||!open(e))continue;
            const auto& row=types[e];
            for(int k=firstWitType[e][firstActual[lo]];k<int(row.size());++k){
                const auto& [s,g]=row[k];
                const int d=anchor[s];
                if(d<lo)continue;
                const int value=dp[d-1]+(e-s+1)*100;
                if(value<=dp[e])continue;
                int q=bestUnused(g);
                const int r=releaseAt[e];
                if(r>=0&&crops[r].start==s&&(q<0||r<q))q=r;
                if(q>=0)dp[e]=value,job[e]=q,when[e]=d;
            }
        }
        vector<Slot> list;
        for(int e=high;e>0;)if(job[e]<0)--e;else{
            newVal+=reward(job[e]);list.push_back({job[e],when[e]});e=when[e]-1;
        }
        if(!(changed||!list.empty())||!annealTry(newVal-loss,temp,thermal,v,-1))return 0;
        int keep=0,oldCount=0;
        auto q=lanes[v].begin();
        for(auto z:lanes[v]){
            if(z.p>=low&&crops[z.id].end<=high){
                ++oldCount;
                if(any_of(list.begin(),list.end(),[&](Slot a){return a.id==z.id&&a.p==z.p;}))++keep;
                else witnessPaint(v,z,-1);
            }else *q++=z;
        }
        lanes[v].erase(q,lanes[v].end());
        for(auto z:list){
            if(releaseAt[crops[z.id].end]!=z.id||!used[z.id])witnessPaint(v,z,1);
            // If p changed the earlier pass uninstalled the old one.
            lanes[v].push_back(z);
        }
        virtualSavings+=2*keep;
        virtualSame+=keep==oldCount&&keep==int(list.size());
        witnessGain+=newVal-loss;++witnessKept;witnessReleased+=loss;
        return newVal-loss;
    }

    int witnessMove(int a,int b,int lo,int hi,bool reverseOrder,int rent=false,double temp=0.0,Rng* thermal=nullptr) {
        if(b<0 && !rent)return virtualSingle(a,lo,hi,temp,thermal);
        vector<pair<int,vector<Slot>>> saved(1+(b>=0));
        saved[0].first=a;if(b>=0)saved[1].first=b;
        bool changed=false;
        int loss=0,earned=0;
        for(auto& [v,prior]:saved){
            prior=lanes[v];auto k=lanes[v].begin();
            for(auto x:prior){
                if(x.p>=lo&&crops[x.id].end<=hi){witnessPaint(v,x,-1);changed=true;loss+=reward(x.id);}
                else *k++=x;
            }
            lanes[v].erase(k,lanes[v].end());
        }
        if(reverseOrder)reverse(saved.begin(),saved.end());
        vector<pair<int,Slot>> added;
        bool solved=false;
        if constexpr(A23_EXACT_PAIR){
            if(b>=0&&hi-lo+1<=24){
                ++exactPairTried;
                if(witnessIndependent(a,b,lo,hi)){
                    const auto plan=pairedCalendar(a,b,lo,hi);
                    solved=true;++exactPairOk;exactPairTotal+=plan.value;
                    if(annealTry(plan.value-loss,temp,thermal,a,b)){
                        exactPairSaved+=max(0,plan.value-loss);
                        witnessGain+=plan.value-loss;++witnessKept;witnessReleased+=loss;++witnessBatches;
                        for(auto x:plan.a){witnessPaint(a,x,1);lanes[a].push_back(x);}
                        for(auto x:plan.b){witnessPaint(b,x,1);lanes[b].push_back(x);}
                        return plan.value-loss;
                    }
                }
            }
        }
        if(!solved)for(auto& [v,prior]:saved){
            auto [z,plan]=witnessProposal(v,lo,hi,rent);
            if(!z)continue;
            earned+=z;
            for(auto x:plan){witnessPaint(v,x,1);lanes[v].push_back(x);added.push_back({v,x});}
        }
        if((changed||!added.empty())&&annealTry(earned-loss,temp,thermal,a,b)){
            witnessGain+=earned-loss;++witnessKept;witnessReleased+=loss;witnessBatches+=b>=0;return earned-loss;
        }
        for(auto i=added.rbegin();i!=added.rend();++i){
            assert(lanes[i->first].back().id==i->second.id);lanes[i->first].pop_back();witnessPaint(i->first,i->second,-1);
        }
        if(changed)for(auto& [v,prior]:saved){
            for(auto x:prior)if(x.p>=lo&&crops[x.id].end<=hi)witnessPaint(v,x,1);
            lanes[v].swap(prior);
        }
        return 0;
    }

    int certificateTrials=0,certificateKept=0,certificateGain=0,certificateBfs=0,certificateLanes=0,certificateUp=0;
    bool reachableQuestion(int v,int d,bool avoiding) {
        ++certificateBfs;
        const auto& off=blocked[1][d];
        if(avoiding){
            if((d>0&&demand[1][d][v])||(d<t&&demand[0][d+1][v]))return false;
        }
        if(root==v&&avoiding)return !witness[d].posDemand[0][root]&&!witness[d].posDemand[1][root];
        if(off[root])return false;
        const int desired=witness[d].posDemand[0][root]+witness[d].posDemand[1][root];
        int met=0,q[400],tail=1;q[0]=root;
        bool seen[400]{};seen[root]=true;
        for(int j=0;j<tail;++j){
            int x=q[j];
            if(!avoiding&&x==v)return true;
            if(avoiding){
                met+=(d>0?demand[1][d][x]:0)+(d<t?demand[0][d+1][x]:0);
                if(met==desired)return true;
            }
            for(int u:graph[x])if(!seen[u]&&!off[u]&&(!avoiding||u!=v))seen[u]=true,q[tail++]=u;
        }
        return avoiding&&met==desired;
    }
    Plan certificatePlan(int v,int low,int high,int idBias=-1) {
        int occ[LAST+1]{},safe[LAST+1]{},live[LAST+1]{};
        for(auto s:lanes[v])for(int d=s.p;d<=crops[s.id].end;++d)occ[d]=1;
        // Build exact queries only where the fixed path cannot already certify
        // reachability or the absence of existing work downstream.
        for(int d=low-1;d<=high;++d){
            if(witPass(v,d))live[d]=1;
            else if(!blocked[1][d][v])live[d]=reachableQuestion(v,d,false);
            if(d<high){
                if(witSafe(v,d))safe[d]=1;
                else if(!blocked[1][d][v])safe[d]=reachableQuestion(v,d,true);
            }
        }
        int last=0,latest[LAST+1]{},dp[LAST+1]{},take[LAST+1],when[LAST+1];
        for(int d=low;d<=high;++d){
            if(!occ[d]&&live[d-1])last=d;
            latest[d]=last;
        }
        int threshold=low;
        for(int d=low;d<=high;++d){
            dp[d]=dp[d-1];take[d]=-1;
            if(occ[d])threshold=d+1;
            if(!safe[d-1])threshold=max(threshold,d);
            if(d<=threshold||!live[d])continue;
            for(auto const& [s,g]:types[d]){
                const int p=latest[s];if(p<threshold)continue;
                const int score=dp[p-1]+d-s+1;
                if(score<dp[d])continue;
                if(score==dp[d]&&dp[d]&&idBias<0)continue;
                const int id=bestUnused(g);
                if(id<0)continue;
                if(score>dp[d]||(id==idBias&&take[d]!=idBias)){
                    dp[d]=score;take[d]=id;when[d]=p;
                }
            }
        }
        vector<Slot> ans;
        for(int d=high;d>=low;)if(take[d]<0)--d;else{
            const int x=take[d];ans.push_back({x,when[d]});d=when[d]-1;
        }
        return {dp[high],move(ans)};
    }
    void recertify(int d,uint32_t key) {
        const vector<unsigned char>* a=d<t?&demand[0][d+1]:nullptr;
        const vector<unsigned char>* b=d?&demand[1][d]:nullptr;
        witness[d].rebuild(graph,root,blocked[1][d],a,b,key);
        if constexpr(A23_WCACHE)for(int v=0;v<n;++v){
            setFlag(blockedWitness[v],d,!witness[d].reachable(v));
            setFlag(neededWitness[v],d,!witness[d].canBlock(v));
        }
    }
    int certificateMove(int v,Rng& rng,int style) {
        ++certificateTrials;
        if(lanes[v].empty())return 0;
        vector<Slot> prior=lanes[v];
        const int i=rng.index(prior.size());
        int low=max(1,prior[i].p-3),high=min(t,crops[prior[i].id].end+3);
        if(style>1){low=max(1,low-4);high=min(t,high+4);}
        int paid=0;
        auto o=lanes[v].begin();
        for(auto q:prior){
            if(q.p>=low&&crops[q.id].end<=high){witnessPaint(v,q,-1);paid+=reward(q.id);}
            else *o++=q;
        }
        lanes[v].erase(o,lanes[v].end());
        auto [score,places]=certificatePlan(v,low,high);
        if(score<=paid){
            for(auto q:prior)if(q.p>=low&&crops[q.id].end<=high)witnessPaint(v,q,1);
            lanes[v].swap(prior);
            return 0;
        }
        Mask dirty{};
        for(auto q:places){
            int d=crops[q.id].end;
            if(!witPass(v,q.p-1))dirty.set(q.p-1);
            if(!witPass(v,d))dirty.set(d);
            for(int z=q.p;z<d;++z)if(!witSafe(v,z))dirty.set(z);
            witnessPaint(v,q,1);lanes[v].push_back(q);
        }
        for(int d=low-1;d<=high;++d)if(dirty.has(d)){recertify(d,rng.next());++certificateUp;}
        const int gain=score-paid;
        witnessGain+=gain;++witnessKept;++certificateKept;certificateGain+=gain;witnessReleased+=paid;
        return gain;
    }

    struct Island {int door;vector<int> cells;};
    vector<Island> islands;
    vector<int> batchDistance;
    int batchTrials=0,batchBuilt=0,batchDp=0,batchWin=0,batchValue=0;
    int batchJobs=0,batchPaid=0,batchIsland=0,batchGate=0,batchSizes=0;
    int64_t batchStates=0,batchTransitions=0;
    int batchBoundSkips=0,batchCompared=0,batchCompWins=0,batchCompLosses=0,batchCompDelta=0;
    void inventoryIslands() {
        islands.clear();
        vector<int> dfsOrder;dfsOrder.reserve(n);
        vector<int> low(n,-1),idx(n,-1);
        auto enter=[&](auto&& self,int v,int p)->void{
            low[v]=idx[v]=dfsOrder.size();dfsOrder.push_back(v);
            for(int w:graph[v])if(w!=p){
                if(idx[w]>=0){low[v]=min(low[v],idx[w]);continue;}
                self(self,w,v);
                low[v]=min(low[v],low[w]);
                const int len=int(dfsOrder.size())-idx[w];
                if(v!=root&&low[w]>=idx[v]&&len>=2&&len<=35){
                    Island z{v,{}};
                    z.cells.insert(z.cells.end(),dfsOrder.begin()+idx[w],dfsOrder.end());
                    islands.push_back(move(z));
                }
            }
        };
        enter(enter,root,-1);
        batchDistance.assign(n,-1);
        vector<int> q{root};batchDistance[root]=0;
        for(int i=0;i<int(q.size());++i)for(int w:graph[q[i]])if(batchDistance[w]<0)
            batchDistance[w]=batchDistance[q[i]]+1,q.push_back(w);
    }
    using JobList=vector<pair<int,Slot>>;
    struct BatchPlan {int value=-1,sync=0,wave=1;JobList jobs;};
    BatchPlan chooseBatch(const vector<int>& cells,int planting,int end,int door,
                           Rng& rng,Clock::time_point stop,int variant,int incumbentValue) {
        using namespace ahc_harvest;
        const int L=cells.size(),times=end-planting;
        if(times<=0||times>MAXTIMES)return {};
        int canEnd[LANES]{};
        unsigned valid=0;
        for(int j=0;j<L;++j){
            const int v=cells[j];
            if(!witPass(v,planting-1))continue;
            int maxD=end;
            for(auto z:lanes[v]){
                const int e=crops[z.id].end;
                if(z.p<=planting&&planting<=e){maxD=planting-1;break;}
                if(z.p>planting)maxD=min(maxD,z.p-1);
            }
            if(maxD<=planting)continue;
            const auto q=neededWitness[v];
            for(int d=planting;d<maxD;++d)if(q.has(d)){maxD=d;break;}
            if(maxD<=planting)continue;
            canEnd[j]=maxD;
        }
        vector<Stage> stage(times);
        vector<array<int,LANES>> ids(times);
        for(int e=planting+1;e<=end;++e){
            const int step=e-planting-1;
            auto& plan=stage[step];auto& tIDs=ids[step];
            const auto& w=witness[e];
            for(int j=0;j<L;++j)if(e<=canEnd[j]&&witPass(cells[j],e)){
                unsigned dep=0;
                const int p=w.start[cells[j]];
                for(int k=0;k<L;++k)if(k!=j&&w.start[cells[k]]<=p&&p<w.end[cells[k]])dep|=1u<<k;
                plan.eligible|=1u<<j;plan.require[j]=dep;
            }
            if(!plan.eligible)continue;
            for(const auto& [s,group]:types[e])if(s>=planting){
                for(int z:group)if(!used[z]){
                    tIDs[plan.cap]=z;
                    plan.value[plan.cap+1]=plan.value[plan.cap]+reward(z);
                    ++plan.cap;if(plan.cap==L)break;
                }
                if(plan.cap==L)break;
            }
            if(plan.cap)valid|=plan.eligible;
        }
        if(std::popcount(valid)<2)return {};
        vector<unsigned> masks{valid};
        int variantTries=1;
        // Keep the full cohort first; the next masks give up the lane(s)
        // with very few feasible harvest dates, not arbitrary crop IDs.
        vector<pair<int,int>> freedom;
        for(int j=0;j<L;++j)if(valid>>j&1){
            int q=0;
            for(auto& x:stage)q+=x.cap>0&&((x.eligible>>j)&1);
            freedom.emplace_back(q,j);
        }
        sort(freedom.begin(),freedom.end());
        if(std::popcount(valid)>=3){
            for(int k=0;k<min(A23_BATCH_MASKS,int(freedom.size()));++k){
                const unsigned z=valid^(1u<<freedom[k].second);
                if(cells[freedom[k].second]!=door||k==0)masks.push_back(z);
            }
            if(freedom.size()>=4&&A23_BATCH_MASKS>=2)
                masks.push_back(valid^(1u<<freedom[0].second)^(1u<<freedom[1].second));
        }
        BatchPlan best;
#if A23_BATCH_BOUND
        std::array<int,LANES> laneUpper{};
        for(const auto& a:stage)if(a.cap)for(int j=0;j<L;++j)if(a.eligible>>j&1)
            laneUpper[j]=max(laneUpper[j],a.value[1]);
#endif
        for(unsigned z:masks){
            if(Clock::now()>=stop)return best;
#if A23_BATCH_BOUND
            int upper=0;for(int j=0;j<L;++j)if(z>>j&1)upper+=laneUpper[j];
            if(upper<=max(best.value,incumbentValue)){++batchBoundSkips;continue;}
#endif
            auto out=variant==2?greedy(stage,L,z):schedule(stage,L,z,[&]{return Clock::now()>=stop;});
            ++batchDp;batchStates+=out.states;batchTransitions+=out.transitions;
            if(out.value<=best.value)continue;
            best.value=out.value;best.sync=std::popcount(z);best.jobs.clear();
            for(int step=0;step<times;++step){
                int idx=0;unsigned mask=out.today[step];
                while(mask){
                    const int k=std::countr_zero(mask);mask&=mask-1;
                    best.jobs.emplace_back(cells[k],Slot{ids[step][idx++],planting});
                }
            }
        }
        return best;
    }
    vector<int> batchChanged;
    int batchChangedLo=1;
    int realStages=0,realMaskTests=0,realMatched=0,realKept=0,realValue=0,realCerts=0;
    int splitPrimaryKept=0,splitWithNewPath=0,splitPrimaryNet=0,splitSecondaryNet=0,splitRecovered=0;
    int splitOffered=0,splitOfferedPrimary=0,splitShadowN=0,splitShadowWins=0,splitShadowLosses=0;
    int splitShadowDirect=0,splitShadowGains=0;
    long long splitShadowUs=0;
    BatchPlan chooseGraphBatch(const vector<int>& cells,int p,int hi,int door,
                               Clock::time_point stop) {
        using namespace ahc_harvest;
        const int N=cells.size(),K=hi-p,M=1<<N;
        if(K<2||K>MAXTIMES)return {};
        const unsigned full=M-1;
        const vector<unsigned char> none(n,0);
        struct LazyBoundary {
            std::optional<ahc_phase::Boundary> state;
            std::array<ahc_phase::Boundary::Answer,MAXMASK> answers;
            std::bitset<MAXMASK> seen;
        };
        vector<LazyBoundary> lazy(K+2);
        auto solve=[&](int k,unsigned q){
            auto& row=lazy[k];
            if(!row.state){
                const int d=p-1+k;
                auto A=d<t?&demand[0][d+1]:&none;
                auto B=d>0?&demand[1][d]:&none;
                row.state.emplace(graph,root,cells,blocked[1][d],*A,*B);
                ++realStages;
            }
            if(!row.seen.test(q)){
                row.answers[q]=row.state->solve(q);
                row.seen.set(q);++realMaskTests;
            }
            return row.answers[q];
        };
        if(!solve(0,0).ok)return {};
        const unsigned visible=solve(0,0).reach&full;
        array<int,LANES> limits{},counts{};
        for(int j=0;j<N;++j){
            const int v=cells[j];int b=hi;
            if(!(visible>>j&1))continue;
            for(auto x:lanes[v]){
                const int e=crops[x.id].end;
                if(x.p<=p&&p<=e){b=p;break;}
                if(x.p>p)b=min(b,x.p-1);
            }
            limits[j]=b;
        }
        vector<array<int,LANES>> ids(K);
        vector<array<int,LANES+1>> totals(K);
        vector<int> size(K);
        vector<unsigned> eligible(K);
        unsigned possible=0;
        for(int x=0;x<K;++x){
            const int e=p+x+1;
            for(int j=0;j<N;++j)if(limits[j]>=e&&solve(x+2,0).reach>>j&1)eligible[x]|=1u<<j;
            if(!eligible[x])continue;
            auto& z=ids[x];
            for(auto& [s,all]:types[e])if(s>=p){
                for(int id:all)if(!used[id]){
                    const int j=size[x];
                    z[j]=id;totals[x][j+1]=totals[x][j]+reward(id);
                    ++size[x];
                    if(size[x]==N)break;
                }
                if(size[x]==N)break;
            }
            if(size[x]){
                possible|=eligible[x];
                for(int j=0;j<N;++j)if(eligible[x]>>j&1)++counts[j];
            }
        }
        const unsigned includeDoor=
            find(cells.begin(),cells.end(),door)!=cells.end()?1u<<(find(cells.begin(),cells.end(),door)-cells.begin()):0;
        vector<pair<int,unsigned>> maskOrder;
        for(unsigned k=possible;k;k=(k-1)&possible)if(solve(1,k).ok&&std::popcount(k)>=2){
            int points=100*std::popcount(k)+int(bool(k&includeDoor))*9;
            for(int j=0;j<N;++j)if(k>>j&1)points+=counts[j];
            maskOrder.emplace_back(-points,k);
        }
        const int cap=min<int>(maskOrder.size(),4);
        partial_sort(maskOrder.begin(),maskOrder.begin()+cap,maskOrder.end());
        BatchPlan best;
        for(int trial=0;trial<cap;++trial){
            const unsigned all=maskOrder[trial].second;
            int dp[MAXMASK],tmp[MAXMASK];uint8_t back[MAXTIMES][MAXMASK]{};
            fill_n(dp,M,-1);dp[0]=0;
            for(int h=0;h<K;++h){
                if(Clock::now()>=stop)return best;
                fill_n(tmp,M,-1);
                for(unsigned b=all;;b=(b-1)&all){
                    if(dp[b]>=0){
                        const unsigned rest=all^b;
                        if(solve(h+2,rest).ok)tmp[b]=max(tmp[b],dp[b]);
                        const unsigned free=rest&eligible[h];
                        for(unsigned a=free;a;a=(a-1)&free){
                            const int len=std::popcount(a);
                            if(len>size[h])continue;
                            const auto q=solve(h+2,rest^a);
                            if(!q.ok||(a&~q.reach))continue;
                            ++batchTransitions;
                            const int value=dp[b]+totals[h][len];
                            if(value>tmp[b|a])tmp[b|a]=value,back[h][b|a]=uint8_t(a);
                        }
                    }
                    if(!b)break;
                }
                copy_n(tmp,M,dp);
            }
            ++batchDp;
            if(dp[all]<=best.value)continue;
            best.value=dp[all];best.jobs.clear();best.sync=std::popcount(all);best.wave=4;
            unsigned q=all;
            for(int h=K-1;h>=0;--h){
                const unsigned a=back[h][q];q^=a;int j=0;
                for(unsigned mask=a;mask;mask&=mask-1){
                    best.jobs.emplace_back(cells[std::countr_zero(mask)],Slot{ids[h][j++],p});
                }
            }
            assert(!q);
            ++realMatched;
        }
        return best;
    }
    void repairBatchCert(int p,int hi,Rng& rng,vector<pair<int,Witness>>* save=nullptr){
        for(int d=p-1;d<=hi;++d){
            bool invalid=false;
            const auto& w=witness[d];
            for(int v=0;v<n;++v){
                if((d<t&&demand[0][d+1][v])||(d>0&&demand[1][d][v]))
                    if(!w.reachable(v)){invalid=true;break;}
            }
            if(invalid){if(save)save->emplace_back(d,witness[d]);recertify(d,rng.next());++realCerts;}
        }
    }
    void restoreBatchCert(const vector<pair<int,Witness>>& save){
        for(const auto& [d,w]:save){
            witness[d]=w;
            if constexpr(A23_WCACHE)for(int v=0;v<n;++v){
                setFlag(blockedWitness[v],d,!w.reachable(v));
                setFlag(neededWitness[v],d,!w.canBlock(v));
            }
        }
    }

    int harvestBatch(int sample,Rng& rng,Clock::time_point stop,int nearby=0,int fromMonth=-1) {
        ++batchTrials;
        if(Clock::now()>=stop)return 0;
        int door=sample;
        vector<int> cells;
        if(!nearby&&!islands.empty()&&(A23_BATCH_GEOM==1||(A23_BATCH_GEOM==2&&(rng.next()&1)))){
            ++batchIsland;
            const auto& island=islands[rng.index(islands.size())];
            door=island.door;cells.push_back(door);
            bool inside[400]{};
            for(int u:island.cells)inside[u]=true;
            for(int j=0;j<int(cells.size())&&int(cells.size())<A23_BATCH_LANES;++j){
                const auto& nb=graph[cells[j]];const int r=rng.index(nb.size());
                for(int k=0;k<int(nb.size())&&int(cells.size())<A23_BATCH_LANES;++k)
                    if(int w=nb[(r+k)%nb.size()];inside[w]){
                        inside[w]=false;cells.push_back(w);
                    }
            }
        }else{
            cells.push_back(sample);bool picked[400]{};picked[sample]=true;
            for(int j=0;j<int(cells.size())&&int(cells.size())<A23_BATCH_LANES;++j){
                const auto& nb=graph[cells[j]];const int r=rng.index(nb.size());
                for(int k=0;k<int(nb.size())&&int(cells.size())<A23_BATCH_LANES;++k)
                    if(int w=nb[(r+k)%nb.size()];w!=root&&!picked[w]){
                        picked[w]=true;cells.push_back(w);
                    }
            }
        }
        if(cells.size()<3)return 0;
        int lo=1+rng.index(max(1,t-A23_BATCH_WINDOW+1));
        if(fromMonth>=1)lo=clamp(fromMonth+int(rng.index(5))-2,1,max(1,t-A23_BATCH_WINDOW+1));
        else if(!lanes[door].empty()){
            const auto z=lanes[door][rng.index(lanes[door].size())];
            lo=clamp(z.p-int(rng.index(4)),1,max(1,t-A23_BATCH_WINDOW+1));
        }
        const int hi=min(t,lo+A23_BATCH_WINDOW-1);
        vector<vector<Slot>> saved;saved.reserve(cells.size());
        int paid=0,removed=0;
        for(int v:cells){
            saved.push_back(lanes[v]);auto o=lanes[v].begin();
            for(auto z:saved.back()){
                if(z.p>=lo&&crops[z.id].end<=hi){
                    witnessPaint(v,z,-1);paid+=reward(z.id);++removed;
                }else *o++=z;
            }
            lanes[v].erase(o,lanes[v].end());
        }
        JobList placed;
#if A23_BATCH_MODE==7 && A23_GRAPH_REGRAFT
        vector<pair<int,Witness>> oldTrees;
        int installedGraph=0;
        int primaryValue=0;
        bool newPath=false;
        int shadowOrdinary=-1;
#endif

        auto install=[&](int v,Slot z){
            witnessPaint(v,z,1);lanes[v].push_back(z);placed.emplace_back(v,z);
        };
        auto rollback=[&]{
#if A23_BATCH_MODE==7 && A23_GRAPH_REGRAFT
            if(!oldTrees.empty()){
                // Roll back secondary insertions while the substitute trees
                // are still active. Then restore the exact pre-recertification
                // metadata of the provisional batch, before undoing it.
                while(int(placed.size())>installedGraph){
                    const auto [v,z]=placed.back();placed.pop_back();
                    assert(lanes[v].back().id==z.id);lanes[v].pop_back();witnessPaint(v,z,-1);
                }
                restoreBatchCert(oldTrees);
            }
#endif
            for(auto it=placed.rbegin();it!=placed.rend();++it){
                const auto [v,z]=*it;
                assert(lanes[v].back().id==z.id);lanes[v].pop_back();
                witnessPaint(v,z,-1);
            }
            for(int j=0;j<int(cells.size());++j){
                const int v=cells[j];
                for(auto z:saved[j])if(z.p>=lo&&crops[z.id].end<=hi)witnessPaint(v,z,1);
                lanes[v].swap(saved[j]);
            }
        };
        if(removed<2){rollback();return 0;}
        ++batchBuilt;
        int gain=0,sync=0,wave=0;
        if constexpr(A23_BATCH_MODE!=0){
            int actual=lo;
            if(!saved[0].empty()){
                for(auto z:saved[0])if(z.p>=lo&&z.p<=lo+3&&crops[z.id].end<=hi){
                    actual=z.p;break;
                }
            }
            BatchPlan best;
            if constexpr(A23_BATCH_MODE==1 || A23_BATCH_MODE==2 || A23_BATCH_MODE==4 || A23_BATCH_MODE==6){
                for(int k=0;k<A23_BATCH_PLANTS;++k)if(actual+k<=hi-2){
                    auto x=chooseBatch(cells,actual+k,hi,door,rng,stop,A23_BATCH_MODE,best.value);
                    if(x.value>best.value)best=move(x);
                }
            }
#if A23_BATCH_MODE==3 || A23_BATCH_MODE==4
            for(int k=0;k<A23_BATCH_PLANTS;++k)if(actual+k<=hi-4){
                auto y=chooseStagger(cells,actual+k,actual+k+A23_STAG_DELTA,hi,stop,A23_STAG_PATTERN);
                if(y.value>best.value)best=move(y);
            }
#endif
#if A23_BATCH_MODE==5 || A23_BATCH_MODE==6
            for(int k=0;k<A23_BATCH_PLANTS;++k){
                int e=hi-k*2;
                if(e>=lo+3){
                    auto q=chooseSharedEnd(cells,lo,e,A23_SHARED_RENT,stop,k);
                    if(q.value>best.value)best=move(q);
                }
            }
#endif
#if A23_BATCH_MODE==7
            for(int k=0;k<A23_BATCH_PLANTS;++k)if(actual+k<hi-2){
                auto q=chooseGraphBatch(cells,actual+k,hi,door,stop);
                if(q.value>best.value)best=move(q);
            }
            // A quotient plan can require a different witness. Do not take a
            // move that still needs gap filling to turn a loss into a gain,
            // since its witness would then have to be rolled back as well.
#if A23_GRAPH_REGRAFT
            if(best.value>0){++splitOffered;splitOfferedPrimary+=(best.value>paid);}
            if constexpr(A23_SPLIT_MODE==3){if(best.value+36<=paid)best.value=-1;}
            else if(best.value<=paid)best.value=-1;
#else
            if(best.value<=paid)best.value=-1;
#endif
#endif
            if(best.value>0){
                // Shared p means no crop is closed in the planting phase.
                // Among due cells the DP ensures every occupied ancestor was
                // harvested either previously or in this same phase.
                gain+=best.value;sync=best.sync;wave=best.wave;
#if A23_BATCH_MODE==3 || A23_BATCH_MODE==4
                if(wave==2)++doubleSelected;
#endif
#if A23_BATCH_MODE==5 || A23_BATCH_MODE==6
                if(wave==3)++endSelected;
#endif
#if A23_BATCH_MODE==7 && A23_GRAPH_REGRAFT
                primaryValue=best.value;
                if constexpr(A23_SPLIT_SHADOW)if(splitShadowN<42){
                    const auto clock=Clock::now();
                    shadowOrdinary=0;
                    JobList ordinary;
                    for(int v:cells){
                        auto [val,extra]=witnessProposal(v,lo,hi,0);
                        shadowOrdinary+=val;
                        for(auto q:extra){
                            witnessPaint(v,q,1);lanes[v].push_back(q);ordinary.emplace_back(v,q);
                        }
                    }
                    for(auto it=ordinary.rbegin();it!=ordinary.rend();++it){
                        const auto [v,q]=*it;
                        assert(lanes[v].back().id==q.id);
                        lanes[v].pop_back();witnessPaint(v,q,-1);
                    }
                    ++splitShadowN;
                    splitShadowDirect+=max(paid,primaryValue)-max(paid,shadowOrdinary);
                    splitShadowUs+=chrono::duration_cast<chrono::microseconds>(Clock::now()-clock).count();
                }
#endif
                for(auto [v,z]:best.jobs)install(v,z);
#if A23_BATCH_MODE==7
                int a=hi,b=lo;
                for(auto [v,z]:best.jobs)a=min(a,z.p),b=max(b,crops[z.id].end);
#if A23_GRAPH_REGRAFT
                installedGraph=placed.size();
                repairBatchCert(a,b,rng,&oldTrees);
                newPath=!oldTrees.empty();
#else
                repairBatchCert(a,b,rng);
#endif
#endif
            }
        }
        // Fill unconstrained gaps; the sequential control gets precisely the
        // same selected cells, cleared crops, and gap-filling operator.
        if(A23_SPLIT_MODE!=1||wave!=4)for(int v:cells){
            if(Clock::now()>=stop)break;
            auto [w,jobs]=witnessProposal(v,lo,hi,0);
            gain+=w;for(auto z:jobs)install(v,z);
        }
#if A23_BATCH_MODE==7 && A23_GRAPH_REGRAFT
        if(shadowOrdinary>=0){
            const int delta=max(paid,gain)-max(paid,shadowOrdinary);
            splitShadowGains+=delta;splitShadowWins+=delta>0;splitShadowLosses+=delta<0;
        }
#endif
#if A23_BATCH_COMPARE
        if(sync&&Clock::now()<stop){
            ++batchCompared;
            const auto collated=placed;
            const int jointValue=gain;
            for(auto it=placed.rbegin();it!=placed.rend();++it){
                const auto [v,z]=*it;assert(lanes[v].back().id==z.id);
                lanes[v].pop_back();witnessPaint(v,z,-1);
            }
            placed.clear();gain=0;
            for(int v:cells){
                if(Clock::now()>=stop)break;
                auto [w,jobs]=witnessProposal(v,lo,hi,0);
                gain+=w;for(auto z:jobs)install(v,z);
            }
            batchCompWins+=jointValue>gain;batchCompLosses+=jointValue<gain;
            batchCompDelta+=jointValue-gain;
            if(jointValue>gain){
                for(auto it=placed.rbegin();it!=placed.rend();++it){
                    const auto [v,z]=*it;assert(lanes[v].back().id==z.id);
                    lanes[v].pop_back();witnessPaint(v,z,-1);
                }
                placed.clear();
                for(auto [v,z]:collated)install(v,z);
                gain=jointValue;
            }else{sync=0;wave=0;}
        }
#endif
        if(gain<=paid){rollback();return 0;}
        if constexpr(A23_BATCH_CHECK){
            const auto now=tasks();assert(exact_valid(root,t,crops,graph,now));
        }
        if(std::find_if(placed.begin(),placed.end(),[&](auto p){return p.first==door;})!=placed.end())++batchGate;
        ++batchWin;
#if A23_BATCH_MODE==3 || A23_BATCH_MODE==4
        if(wave==2)++doubleKept;
#endif
#if A23_BATCH_MODE==5 || A23_BATCH_MODE==6
        if(wave==3){++endKept;endValue+=gain-paid;}
#endif
#if A23_BATCH_MODE==7
        if(wave==4){
            ++realKept;realValue+=gain-paid;
            splitPrimaryKept+=primaryValue>paid;
            splitRecovered+=primaryValue<=paid;
            splitWithNewPath+=newPath;
            splitPrimaryNet+=primaryValue-paid;
            splitSecondaryNet+=gain-primaryValue;
        }
#endif
        batchValue+=gain-paid;batchJobs+=placed.size();batchPaid+=paid;batchSizes+=sync;
#if A23_EARLY_FOLLOW
        batchChanged=cells;batchChangedLo=lo;
#endif
        return gain-paid;
    }

    int earlyBatchTries=0,earlyBatchKept=0,earlyBatchValue=0,earlyBatchSync=0,earlyBatchStop=0;
    long long earlyBatchUs=0;
    int earlyFollowN=0,earlyFollowGain=0,earlyFollowKept=0;
    int earlyHarvest(Clock::time_point stop, bool fixed) {
        vector<int> cells;
        for(int a=0;a<n;++a)if(a!=root)cells.push_back(a);
        Rng draw;draw.state^=4328543510135ULL;
        const auto init=Clock::now();
        inventoryIslands();
#if A23_EARLY_ISLAND_ONLY
        if(islands.empty())return 0;
#endif
        buildWitness(draw,1,0);
        const int oldBatchWin=batchWin,oldSync=batchSizes;
        const auto startTrials=batchTrials;
        int score=0,stale=0;
        vector<pair<int,int>> frontier;
        for(int i=0;fixed?i<90:Clock::now()<stop;++i){
            if(i&&i%70==0)buildWitness(draw,1,i/70);
            int v=cells[draw.index(cells.size())],at=-1;
#if A23_EARLY_FOLLOW
            if(!frontier.empty()&&i%A23_EARLY_FOLLOW==1){
                const auto [w,p]=frontier.back();frontier.pop_back();v=w;at=p;
                ++earlyFollowN;
            }
#endif
            const int inc=harvestBatch(v,draw,fixed?Clock::time_point::max():stop,at>=1,at);
            score+=inc;
#if A23_EARLY_FOLLOW
            if(inc>0){
                if(at>=1)++earlyFollowKept,earlyFollowGain+=inc;
                bool seen[400]{};
                for(int a:batchChanged)seen[a]=true;
                vector<int> nb;
                for(int a:batchChanged)for(int w:graph[a])if(w!=root&&!seen[w])seen[w]=true,nb.push_back(w);
                for(int j=0;j<min(5,int(nb.size()));++j){
                    const int k=j+draw.index(nb.size()-j);swap(nb[j],nb[k]);
                    if(frontier.size()<24)frontier.emplace_back(nb[j],batchChangedLo);
                }
            }
#endif
#if A23_EARLY_ADAPT
            stale=inc?0:stale+1;
            if(!fixed&&stale>=38&&Clock::now()-init>=chrono::milliseconds(26)){
                ++earlyBatchStop;break;
            }
#endif
        }
        // During the trial the witness state was updated, not the exact
        // articulation snapshots used by append. If there was no commit,
        // the two representations stayed on the original schedule.
        if(score>0)phaseRange(1,t);
        earlyBatchTries=batchTrials-startTrials;earlyBatchKept=batchWin-oldBatchWin;
        earlyBatchValue=score;earlyBatchSync=batchSizes-oldSync;
        earlyBatchUs=chrono::duration_cast<chrono::microseconds>(Clock::now()-init).count();
        return score;
    }

    void suggestWitness(Clock::time_point stop,int style,int level,int fixed=0,int rent=0) {
        inventoryIslands();
        Rng batchRng;
        Rng rng;int epoch=0,fit=0;
        const auto begin=Clock::now();
        auto best=tasks();
        int net=0,peak=0;
        vector<int> cells(n-1);for(int i=0,j=0;i<n;++i)if(i!=root)cells[j++]=i;
        for(int i=0;fixed?i<fixed:Clock::now()<stop;++i){
            if(i==0||((style&4)&&i%140==0)){
                if constexpr(A23_ANNEAL==1)if(i>0&&(fit>750||net+18<peak)){
                    resetPlanting(best);net=peak;witnessGain=peak;fit=0;++resetEpochs;
                }
                buildWitness(rng,style,epoch++);
                if(style&8)stable_sort(cells.begin(),cells.end(),[&](int a,int b){
                    if(i>0) return pair(lanes[a].size(),a)<pair(lanes[b].size(),b);
                    int x=0,y=0;
                    for(int d:{4,16,32,48,64,80,94})if(d<t){x+=witness[d].end[a]-witness[d].start[a];y+=witness[d].end[b]-witness[d].start[b];}
                    return pair(x,a)<pair(y,b);
                });
            }
            ++witnessTrials;
            const int v=(style&8)&&i<int(cells.size())?cells[i]:cells[rng.index(cells.size())];
            int u=-1,lo=1,hi=t;
            if((style&2)&&i%3==0){
                if(!graph[v].empty()){
                    u=graph[v][rng.index(graph[v].size())];
                    if(u==root)u=-1;
                }
                if((style&16)&&u>=0&&!graph[u].empty()){
                    const int w=graph[u][rng.index(graph[u].size())];
                    if(w!=v&&w!=root)u=w;
                }
                if(u>=0&&i%4&& !lanes[v].empty()){
                    auto x=lanes[v][rng.index(lanes[v].size())];
                    lo=max(1,x.p-level);hi=min(t,crops[x.id].end+level);
                }
            }
            if(A23_FORCED_FAMILY&&u<0&&i%2&&!graph[v].empty()){
                const int test=graph[v][rng.index(graph[v].size())];
                if(test!=root)u=test;
            }
            const double elapsed=fixed?double(i)/fixed:
                double((Clock::now()-begin).count()) / max<int64_t>(1,(stop-begin).count());
            const double cover=max(0.0,1.0-elapsed);
            const double temp=A23_ANNEAL?0.32+cover*cover*2.35:0.0;
            int y=i%1000000000==999999999?harvestBatch(v,batchRng,fixed?Clock::time_point::max():stop):A23_CERTIFICATE&&i%A23_CERT_EVERY==A23_CERT_EVERY-1?certificateMove(v,rng,A23_CERTIFICATE)
                      :witnessMove(v,u,lo,hi,(i&1)&&u>=0,rent,temp,&rng);
            net+=y;
            if(net>peak){peak=net;best=tasks();fit=0;++annealUpdates;}else ++fit;
        }
        if(net!=peak||A23_ANNEAL)resetPlanting(best);
        assert(peak>=0);
        witnessGain=peak;actualNet+=peak;
    }

    int exactPairTried=0,exactPairOk=0,exactPairSaved=0,exactPairTotal=0;
    bool witnessIndependent(int a,int b,int lo,int hi)const{
        for(int day=lo-1;day<=hi;++day){
            const auto& w=witness[day];
            if((w.start[a]<=w.start[b]&&w.start[b]<w.end[a])||
               (w.start[b]<=w.start[a]&&w.start[a]<w.end[b]))return false;
        }
        return true;
    }
    using CandidateList=vector<vector<Slot>>;
    CandidateList allIntervals(int v,int lo,int hi) const {
        int latest[LAST+1]{},busy[LAST+1]{};
        for(auto a:lanes[v])fill(busy+a.p,busy+crops[a.id].end+1,1);
        for(int d=lo;d<=hi;++d){
            latest[d]=!busy[d]&&witPass(v,d-1)?d:latest[d-1];
        }
        CandidateList candidates(hi-lo+2);
        int need=lo;
        for(int e=lo;e<=hi;++e){
            if(busy[e])need=e+1;
            if(!witSafe(v,e-1))need=max(need,e);
            if(e<=need||!witPass(v,e))continue;
            for(auto& [s,g]:types[e]){
                int p=latest[s];if(p<need)continue;
                int id=bestUnused(g);
                if(id>=0){
                    candidates[e-lo+1].push_back({id,p});
                    int second=bestUnused(g,id);
                    if(second>=0)candidates[e-lo+1].push_back({second,p});
                }
            }
        }
        return candidates;
    }
    struct DualPlan{int value;vector<Slot> a,b;};
    DualPlan pairedCalendar(int a,int b,int lo,int hi) const {
        constexpr int D=25;
        const int K=hi-lo+1;
        assert(K<D);
        auto jobsA=allIntervals(a,lo,hi),jobsB=allIntervals(b,lo,hi);
        struct Node {int val=-1000000;int8_t i=-1,j=-1;Slot a{-1,0},b{-1,0};};
        Node best[D][D]{};
        int mm[D][D],col[D][D],row[D][D];
        best[0][0].val=0;
        const auto value=[&](int z){return best[z/D][z%D].val;};
        auto combine=[&](int a,int b){return value(a)>=value(b)?a:b;};
        auto relax=[&](int i,int j,int past,Slot a,Slot b){
            const int add=(a.id>=0?reward(a.id):0)+(b.id>=0?reward(b.id):0);
            if(value(past)<0)return;
            auto& r=best[i][j];const int v=value(past)+add;
            if(r.val<v)r={v,int8_t(past/D),int8_t(past%D),a,b};
        };
        for(int e=1;e<=K;++e){
            if(jobsA[e].empty()&&jobsB[e].empty())continue;
            for(int i=0;i<e;++i)for(int j=0;j<e;++j){
                const int z=i*D+j;
                col[i][j]=i?combine(z,col[i-1][j]):z;
                row[i][j]=j?combine(z,row[i][j-1]):z;
                mm[i][j]=j?combine(col[i][j],mm[i][j-1]):col[i][j];
            }
            for(int j=0;j<e;++j)for(auto x:jobsA[e])relax(e,j,col[x.p-lo][j],x,{-1,0});
            for(int i=0;i<e;++i)for(auto x:jobsB[e])relax(i,e,row[i][x.p-lo],{-1,0},x);
            for(auto x:jobsA[e])for(auto y:jobsB[e])if(x.id!=y.id)
                relax(e,e,mm[x.p-lo][y.p-lo],x,y);
        }
        int i=0,j=0;
        for(int x=0;x<=K;++x)for(int y=0;y<=K;++y)
            if(best[x][y].val>best[i][j].val)i=x,j=y;
        DualPlan out{best[i][j].val,{},{}};
        while(i||j){
            const auto d=best[i][j];assert(d.i>=0&&d.j>=0);
            if(d.a.id>=0)out.a.push_back(d.a);
            if(d.b.id>=0)out.b.push_back(d.b);
            i=d.i;j=d.j;
        }
        return out;
    }

    int primCount=0,primGain=0,repackGain=0,repackCount=0,primDone=0;
    int64_t primUs=0,repackUs=0,snapshotUs=0;
    pair<int,int> append(vector<Task>& answer, Clock::time_point stop,
        Clock::time_point first={}) {
        const auto mark=Clock::now();if(first==Clock::time_point{})first=stop;
        vector<int> cells(n);iota(cells.begin(),cells.end(),0);
        auto filled=[&](int u){int f=0;for(auto x:lanes[u])f+=crops[x.id].end-x.p+1;return f;};
        sort(cells.begin(),cells.end(),[&](int a,int b){return pair{filled(a),a}<pair{filled(b),b};});
        int attempted=0,gain=0;
        int progress=0;
        for(int i=0;i<n;){
            progress=i;
            if(!A23_FX_GRAPH&&Clock::now()>=first)break;
            int best=0,v=-1;vector<Slot> todo;
            for(int j=0;j<8&&i+j<n;++j){
                int c=cells[i+j];
                auto [w,plan]=proposal(c);++attempted;
                if(w>best){best=w;v=c;todo=move(plan);}
            }
            if(v<0){i+=8;progress=i;continue;}
            apply(v,todo,answer);gain+=best;
            // Reconsider the other lanes in this small group after a placement.
        }
        primDone=progress>=n;primCount=attempted;primGain=gain;
        const auto firstAt=Clock::now();primUs=chrono::duration_cast<chrono::microseconds>(firstAt-mark).count();
        if constexpr(GRAPH_REPACK){
            int swaps=0,extra=0;
            int trials=0;
            Rng rng;
            for(int j=0;A23_FX_GRAPH?j<A23_FX_GRAPH:Clock::now()<stop;++j){
                const int v=j<n?cells[j]:cells[rng.index(n)];
                ++trials;int inc=repack(v);
                swaps+=inc>0;
                extra+=inc;
            }
            answer=tasks();gain+=extra;repackCount=trials;repackGain=extra;
#ifdef AHC023_GATE_DIAGNOSTICS
            std::cerr<<"REPACK "<<extra<<' '<<swaps<<'\n';
#endif
        }
        repackUs=chrono::duration_cast<chrono::microseconds>(Clock::now()-firstAt).count();
        return {gain,attempted};
    }
};

Diagnostic improve(int root,int t,const vector<Crop>& crop,const vector<int>& parent,
                   const vector<vector<int>>& child,const vector<int>& order,
                   const vector<vector<int>>& adj,vector<Task>& ans,Clock::time_point stop){
    Planner plan(root,t,crop,parent,child,order,ans);
    vector<int> mutableCells,internals;
    for(auto it=order.rbegin();it!=order.rend();++it)if(*it!=root){
        mutableCells.push_back(*it);
        if(!child[*it].empty())internals.push_back(*it);
    }
    const auto treeStop=stop-chrono::milliseconds(GRAPH_MS);
    for(int sweep=0;sweep<2;++sweep)
        for(int v:mutableCells)if(A23_FX_TREE||Clock::now()<treeStop)plan.reopt(v);
    plan.diag.shared=plan.total();
    Rng rng;
    int round=0;
    int proposals=0;
    int passes=0;
    while(!mutableCells.empty()&&(A23_FX_TREE?passes<A23_FX_TREE:Clock::now()<treeStop)) {
        ++passes;
        if constexpr(SLAB_FREQ>0) {
            if(++proposals%SLAB_FREQ==0&&!internals.empty()){
                plan.proposeSlab(internals[rng.index(internals.size())],rng);
                continue;
            }
        }
        if constexpr (AHC023_GATE_POLICY>=2) {
            if(round++%3==0&&!internals.empty()){
                plan.proposeGate(internals[rng.index(internals.size())],rng);
                continue;
            }
        }
        plan.reopt(mutableCells[rng.index(mutableCells.size())]);
    }
    auto candidate=plan.tasks();
    cerr<<" cache_hit="<<plan.cacheHits()<<" cache_queries="<<plan.cacheQueries()
        <<" cache_records="<<plan.cacheRecords()<<' ';

    plan.diag.raw=plan.total();
#ifdef AHC023_GATE_DIAGNOSTICS
    if constexpr(SLAB_FREQ>0)cerr<<"SLAB "<<plan.slabTried<<' '<<plan.slabAccepted<<' '<<plan.slabGain<<' '<<plan.slabCleared<<'\n';
#endif
    if constexpr(GRAPH_MS>0) {
        if(!exact_valid(root,t,crop,adj,candidate)){
            plan.diag.fallback=1;plan.diag.raw=plan.diag.initial;
            cerr<<" route_fallback=1 ";
            return plan.diag;
        }
        const auto gm=Clock::now();
        PhaseAccess real(t,root,crop,adj,candidate);
        real.snapshotUs=chrono::duration_cast<chrono::microseconds>(Clock::now()-gm).count();
        const auto opt=stop-chrono::milliseconds(A23_ARM?A23_CHANGE:0);
        const auto earlyStop=min(opt,Clock::now()+chrono::milliseconds(85));
        plan.diag.raw+=real.earlyHarvest(earlyStop,A23_FX_GRAPH!=0);
        candidate=real.tasks();
        cerr<<" early_batch_n="<<real.earlyBatchTries<<" early_batch_kept="<<real.earlyBatchKept
            <<" early_batch_points="<<real.earlyBatchValue<<" early_batch_sync="<<real.earlyBatchSync
            <<" early_follow_n="<<real.earlyFollowN<<" early_follow_kept="<<real.earlyFollowKept<<" early_follow_gain="<<real.earlyFollowGain<<" early_batch_stop="<<real.earlyBatchStop<<" early_batch_us="<<real.earlyBatchUs<<' ';
        auto [gain,tries]=real.append(candidate,opt,A23_FINISH_PASS?stop:opt);
        plan.diag.raw+=gain;
        cerr<<"tree_area="<<plan.diag.raw-gain<<" append_pts="<<real.primGain
            <<" repack_pts="<<real.repackGain<<" append_complete="<<real.primDone
            <<" prepare_us="<<real.snapshotUs<<" append_us="<<real.primUs
            <<" repack_us="<<real.repackUs<<" repack_trials="<<real.repackCount<<' ';
        if constexpr(A23_ARM==1){
            real.suggestRelease(stop,A23_STYLE,A23_DEPTH,A23_LIMIT,A23_FX_CHANGE);
            candidate=real.tasks();
            plan.diag.raw+=real.actualNet;
            cerr<<"gate_proposals="<<real.releaseTried<<" gate_accept="<<real.releaseAccepted
                <<" gate_area="<<real.maskCells<<" gate_fit="<<real.tryCells<<" candidate_n="<<real.candidatesSeen
                <<" rescue="<<real.relocated<<" gross="<<real.archiveGain<<" lost="<<real.lostValue
                <<" gate_gain="<<real.actualNet<<" common="<<real.endpointCommon<<" already="<<real.endpointAlready<<' ';
        }
        if constexpr(A23_ARM==2){
            real.suggestPath(stop,A23_STYLE,A23_DEPTH,A23_FX_CHANGE);
            candidate=real.tasks();
            plan.diag.raw+=real.actualNet;
            cerr<<"path_proposals="<<real.pathTrials<<" path_fit="<<real.pathFit<<" path_kept="<<real.pathKept
                <<" path_rescue="<<real.pathRescue<<" second_door="<<real.pathDoor
                <<" second_kept="<<real.pathDoorKept<<" path_gain="<<real.pathGain<<' ';
        }
        if constexpr(A23_ARM==3){
            real.suggestWitness(stop,A23_STYLE,A23_DEPTH,A23_FX_CHANGE,A23_RENT);
            candidate=real.tasks();plan.diag.raw+=real.actualNet;
            cerr<<"witness_trials="<<real.witnessTrials<<" witness_kept="<<real.witnessKept<<" witness_refresh="<<real.witnessRefresh
                <<" virtual_n="<<real.virtualCalls<<" virtual_same="<<real.virtualSame<<" virtual_preserved="<<real.virtualSavings <<" batch_try="<<real.batchTrials<<" batch_built="<<real.batchBuilt<<" batch_dp="<<real.batchDp
        <<" batch_kept="<<real.batchWin<<" batch_gain="<<real.batchValue<<" batch_jobs="<<real.batchJobs
        <<" batch_island="<<real.batchIsland<<" batch_gate="<<real.batchGate<<" batch_sync="<<real.batchSizes
        <<" batch_states="<<real.batchStates<<" batch_steps="<<real.batchTransitions<<" batch_paid="<<real.batchPaid
        <<" batch_skips="<<real.batchBoundSkips<<" batch_counterfactual="<<real.batchCompared
        <<" batch_counter_win="<<real.batchCompWins<<" batch_counter_loss="<<real.batchCompLosses
        <<" batch_counter_delta="<<real.batchCompDelta <<" q_stage="<<real.realStages<<" q_masks="<<real.realMaskTests<<" q_matched="<<real.realMatched
                <<" q_kept="<<real.realKept<<" q_gain="<<real.realValue<<" q_cert="<<real.realCerts
                <<" split_offered="<<real.splitOffered<<" split_raw_positive="<<real.splitOfferedPrimary
                <<" split_direct="<<real.splitPrimaryKept<<" split_recover="<<real.splitRecovered<<" split_new_route="<<real.splitWithNewPath
                <<" split_primary_net="<<real.splitPrimaryNet<<" split_secondary="<<real.splitSecondaryNet
                <<" split_shadow="<<real.splitShadowN<<" split_primary_delta="<<real.splitShadowDirect
                <<" split_combined_delta="<<real.splitShadowGains<<" split_shadow_win="<<real.splitShadowWins
                <<" split_shadow_loss="<<real.splitShadowLosses<<" split_shadow_us="<<real.splitShadowUs<<" witness_pair="<<real.witnessBatches<<" witness_regrown="<<real.witnessReleased
                <<" witness_gain="<<real.witnessGain<<" two_lane="<<real.exactPairTried
                <<" two_lane_exact="<<real.exactPairOk<<" two_lane_gains="<<real.exactPairSaved
                <<" neutral="<<real.annealed<<" uphill="<<real.thermalAccepted<<" resets="<<real.resetEpochs
                <<" record_updates="<<real.annealUpdates<<" certificate_trial="<<real.certificateTrials
                <<" certificate_kept="<<real.certificateKept<<" certificate_bfs="<<real.certificateBfs
                <<" certificate_gain="<<real.certificateGain<<" refreshed_days="<<real.certificateUp<<' ';
        }
#ifdef AHC023_GATE_DIAGNOSTICS
        cerr<<"DETOUR "<<gain<<' '<<tries<<'\n';
#endif
    }
    if(plan.diag.raw>=plan.diag.initial&&exact_valid(root,t,crop,adj,candidate))
        ans=std::move(candidate);
    else plan.diag.fallback=1,plan.diag.raw=plan.diag.initial;
    return plan.diag;
}

struct LeafAlignStats {int released=0,objective0=0,objective=0,tried=0,kept=0,leaves=0;};
LeafAlignStats alignLeafCalendars(const vector<int>& order,const vector<int>& par,
                 const vector<vector<int>>& children,const vector<Crop>& crops,int root,int t,
                 vector<Task>& ans,Clock::time_point stop,int mode,int fixed=0){
    const int n=children.size();
    vector<int> leaves,where(n,-1);
    for(int v:order)if(v!=root&&children[v].empty()){
        where[v]=leaves.size();leaves.push_back(v);
    }
    LeafAlignStats stat;stat.leaves=leaves.size();
    if(leaves.size()<2)return stat;
    vector<vector<int>> jobs(leaves.size());
    vector<int> owner(crops.size(),-1);
    for(int j=0;j<int(ans.size());++j){
        const auto x=ans[j];assert(where[x.cell]>=0);
        jobs[where[x.cell]].push_back(j);owner[x.crop]=x.cell;
    }
    vector<array<uint16_t,LAST+1>> plant(n),harvest(n);
    vector<int> count(n),peak(n),rank(n);
    vector<vector<int>> reach(n);
    for(int k=0;k<int(leaves.size());++k)
        for(int v=par[leaves[k]];v>=0;v=par[v]){++count[v];reach[v].push_back(k);}
    vector<vector<int>> startsAt(t+1);
    for(int i=0;i<int(crops.size());++i)if(owner[i]<0)startsAt[crops[i].end].push_back(crops[i].start);
    for(auto& row:startsAt){sort(row.begin(),row.end());row.erase(unique(row.begin(),row.end()),row.end());}
    auto install=[&](int ancestor,int schedule,int sign){
        if(sign<0){
            for(int i:jobs[schedule]){
                const auto q=ans[i];
                assert(plant[ancestor][q.start]>0&&harvest[ancestor][crops[q.crop].end]>0);
                --plant[ancestor][q.start];--harvest[ancestor][crops[q.crop].end];
            }
        }else{
            for(int i:jobs[schedule]){
                const auto q=ans[i];++plant[ancestor][q.start];++harvest[ancestor][crops[q.crop].end];
            }
        }
    };
    auto merit=[&](int ancestor){
        if(mode==1){
            int z=0;for(int d=1;d<=t;++d)z+=int(plant[ancestor][d]>0)+int(harvest[ancestor][d]>0);
            return 2*t-z;
        }
        int dp[LAST+1]{};
        int lastp=0,lasth=0;
        for(int d=1;d<=t;++d){
            dp[d]=dp[d-1];
            if(plant[ancestor][d])lastp=d;
            const int threshold=max(lastp,lasth+1);
            const auto& g=startsAt[d];
            // dp[s-1] can grow by at most one per day extension only if
            // job weights fixed length? It can jump when a long interval
            // ends, so retain all eligible starts, not just the smallest.
            for(auto it=lower_bound(g.begin(),g.end(),threshold);it!=g.end();++it)
                 dp[d]=max(dp[d],dp[*it-1]+d-*it+1);
            if(harvest[ancestor][d])lasth=d;
        }
        return dp[t];
    };
    vector<int> current(leaves.size());iota(current.begin(),current.end(),0);
    for(int i=0;i<int(leaves.size());++i){for(int v=par[leaves[i]];v>=0;v=par[v])install(v,i,1);}
    vector<int> start;
    for(int v=0;v<n;++v)if(v!=root&&count[v]>1){peak[v]=merit(v);stat.objective0+=peak[v];start.push_back(v);}
    stat.objective=stat.objective0;
    if(start.empty())return stat;
    Rng rng;
    for(int it=0;fixed?it<fixed:Clock::now()<stop;++it){
        int a,b;
        if(it%4){
            int p=start[rng.index(start.size())];
            a=reach[p][rng.index(reach[p].size())];
            b=(it%9)?rng.index(leaves.size()):reach[p][rng.index(reach[p].size())];
        }else{
            a=rng.index(leaves.size());b=rng.index(leaves.size());
        }
        if(a==b||par[leaves[a]]==par[leaves[b]])continue;
        vector<pair<int,int>> path;
        int u=par[leaves[a]],v=par[leaves[b]];
        vector<int> aa,bb;
        for(int x=u;x>=0;x=par[x])aa.push_back(x);
        for(int x=v;x>=0;x=par[x])bb.push_back(x);
        while(!aa.empty()&&!bb.empty()&&aa.back()==bb.back())aa.pop_back(),bb.pop_back();
        for(int x:aa)if(x!=root&&count[x]>1)path.push_back({x,0});
        for(int x:bb)if(x!=root&&count[x]>1)path.push_back({x,1});
        if(path.empty())continue;
        ++stat.tried;
        int altered=0;
        vector<int> newer;
        for(auto [x,who]:path){
            install(x,current[who?b:a],-1);install(x,current[who?a:b],1);
            const int y=merit(x);altered+=y-peak[x];newer.push_back(y);
        }
        bool accept=altered>0;
        if(mode>=3&&altered==0){
            int singles=0;
            for(size_t j=0;j<path.size();++j)singles+=(newer[j]-peak[path[j].first])>0;
            accept=singles>0&&(rng.next()&8);
        }
        if(accept){
            swap(current[a],current[b]);++stat.kept;stat.objective+=altered;
            for(size_t j=0;j<path.size();++j)peak[path[j].first]=newer[j];
        }else for(auto [x,who]:path){
            install(x,current[who?a:b],-1);install(x,current[who?b:a],1);
        }
    }
    for(int j=0;j<int(leaves.size());++j)for(int k:jobs[current[j]])ans[k].cell=leaves[j];
    if(mode>=2)stat.released=stat.objective-stat.objective0;
    return stat;
}

} // namespace gate_lns

// https://github.com/tokotoko7777/ahc-workspace/tree/research/ahc-playbook/docs/ahc023-room-stock
// MIT. Exact maximization for a small number of multiple-choice bundles sharing integer stock.
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <compare>
#include <numeric>
#include <tuple>
#include <utility>
#include <vector>
namespace ahc_choice_stock {
struct Need {int type,n;auto operator<=>(const Need&) const=default;};
struct Bundle {int value=0;std::vector<Need> stock;};
struct Choice {
    int value=0;
    std::vector<int> chosen;
    std::int64_t visits=0,refused=0;
    bool complete=true;
};
inline bool fits(const Bundle& b,const std::vector<int>& qty) {
    for(auto [i,n]:b.stock){
        assert(0<=i&&i<int(qty.size())&&n>0);
        if(n>qty[i])return false;
    }
    return true;
}
inline void change(const Bundle& b,std::vector<int>& qty,int sign) {
    for(auto [i,n]:b.stock){qty[i]+=sign*n;assert(qty[i]>=0);}
}
// Option zero in every list is a collectively feasible baseline. Needs in
// a bundle must be pre-aggregated (one entry per distinct stock ID).
inline Choice sequential(const std::vector<std::vector<Bundle>>& room,std::vector<int> avail){
    const int n=room.size();Choice best;best.chosen.resize(n);
    for(const auto& z:room){assert(!z.empty());change(z[0],avail,-1);}
    for(int i=0;i<n;++i){
        const auto& z=room[i];change(z[0],avail,1);
        int p=0;
        for(int j=1;j<int(z.size());++j){
            ++best.visits;
            if(z[p].value>=z[j].value)continue;
            if(!fits(z[j],avail)){++best.refused;continue;}
            p=j;
        }
        best.value+=z[p].value;change(z[p],avail,-1);best.chosen[i]=p;
    }
    return best;
}
template<class Continue>
inline Choice exact(const std::vector<std::vector<Bundle>>& room,std::vector<int> avail,Continue&& next){
    const int n=room.size();
    Choice best=sequential(room,avail);
    std::vector<int> id(n),choose(n),upper(n+1);
    std::iota(id.begin(),id.end(),0);
    std::sort(id.begin(),id.end(),[&](int a,int b){
        return std::pair(room[a].size(),a)<std::pair(room[b].size(),b);
    });
    std::vector<std::vector<int>> rank(n);
    for(int i=n-1;i>=0;--i){
        const auto& R=room[id[i]];
        auto& z=rank[i];z.resize(R.size());
        std::iota(z.begin(),z.end(),0);
        std::sort(z.begin(),z.end(),[&](int a,int b){return std::pair(-R[a].value,a)<std::pair(-R[b].value,b);});
        upper[i]=upper[i+1]+R[z[0]].value;
    }
    auto dfs=[&](auto&& go,int k,int value)->void {
        if(value+upper[k]<=best.value||!best.complete)return;
        if(k==n){best.value=value;best.chosen=choose;return;}
        const int dest=id[k];const auto& R=room[dest];
        for(int i:rank[k]){
            if(value+R[i].value+upper[k+1]<=best.value)break;
            if((best.visits&63)==0&&!next()){
                best.complete=false;return;
            }
            ++best.visits;
            if(!fits(R[i],avail)){++best.refused;continue;}
            choose[dest]=i;change(R[i],avail,-1);
            go(go,k+1,value+R[i].value);
            change(R[i],avail,1);
            if(!best.complete)return;
        }
    };
    dfs(dfs,0,0);
    return best;
}
}

namespace room_stock023 {
using gate_lns::Clock;
using gate_lns::Mask;
using gate_lns::Phases;
using ahc_choice_stock::Bundle;
struct R23Slot { int type,cell,day; };
struct R23Plan { Bundle req; std::vector<R23Slot> jobs; std::vector<std::tuple<int,int,int>> signature; };
struct Room23 {
   int door=-1;
   std::vector<int> nodes;
   Phases outside;
   std::vector<R23Plan> plan;
};
struct Calendar23 {
    int T,B;
    std::vector<int> type;
    std::vector<std::vector<int>> ends,ids;
    Calendar23(int t,const std::vector<Crop>& crops):T(t),B(t+1),type(crops.size()),ends(B),ids(B*B){
        for(int k=0;k<int(crops.size());++k){
            auto [s,d]=crops[k];int type0=s*B+d;type[k]=type0;
            if(ids[type0].empty())ends[d].push_back(type0);
            ids[type0].push_back(k);
        }
        for(auto& z:ends)std::sort(z.begin(),z.end());
    }
    int s(int u)const{return u/B;}
    int e(int u)const{return u%B;}
    int value(int u)const{return e(u)-s(u)+1;}
    Phases closed(const std::vector<R23Slot>& P) const{
        Phases z;
        for(auto y:P){int t=e(y.type);
            for(int d=y.day+1;d<=t;++d)z.plant.set(d);
            for(int d=y.day;d<t;++d)z.harvest.set(d);
        }
        return z;
    }
    std::vector<R23Slot> lane(int v,int lo,int hi,const Phases& outside,const Phases& children,
                             const std::vector<int>& avail,const std::vector<int>& stock,int price)const{
        if(lo>hi)return {};
        int latest[101]{},dp[101]{},pick[101]{},actual[101]{};
        int l=0,lastP=0,lastH=0;
        for(int d=lo;d<=hi;++d){if(!outside.plant.has(d))l=d;latest[d]=l;}
        for(int d=1;d<=hi;++d){
            if(children.plant.has(d))lastP=d;
            if(d>=lo){
                dp[d]=dp[d-1];pick[d]=-1;
                if(!outside.harvest.has(d)){
                    const int low=std::max({lo,lastP,lastH+1});
                    for(int u:ends[d]){
                        if(avail[u]==0)continue;
                        int p=latest[s(u)];if(p<low)continue;
                        const int gain=dp[p-1]+64*value(u)-price/(stock[u]+1);
                        if(gain>dp[d])dp[d]=gain,pick[d]=u,actual[d]=p;
                    }
                }
            }
            if(children.harvest.has(d))lastH=d;
        }
        std::vector<R23Slot> R;
        for(int d=hi;d>=lo;){
            if(pick[d]<0){--d;continue;}
            R.push_back({pick[d],v,actual[d]});d=actual[d]-1;
        }
        std::reverse(R.begin(),R.end());return R;
    }
    R23Plan package(std::vector<R23Slot> R) const {
        R23Plan p;p.jobs=std::move(R);
        std::vector<int> t;
        for(auto q:p.jobs){p.req.value+=value(q.type);t.push_back(q.type);p.signature.emplace_back(q.cell,q.day,q.type);}
        std::sort(p.signature.begin(),p.signature.end());
        std::sort(t.begin(),t.end());
        for(size_t i=0;i<t.size();){
            size_t j=i+1;while(j<t.size()&&t[j]==t[i])++j;
            p.req.stock.push_back({t[i],int(j-i)});i=j;
        }
        return p;
    }
};
static void room_soft23(Clock::time_point begin, Clock::time_point stop, int root, int t,
                       const Calendar23& C, const std::vector<Room23>& rooms,
                       const std::vector<int>& city, const std::vector<int>& stock,
                       const std::vector<Crop>& crop, const std::vector<std::vector<int>>& adj,
                       std::vector<Task>& answer,std::vector<int>* guide=nullptr,
                       const std::vector<int>* seed=nullptr) {
#if ROOM_FAST_COORD23
    struct FastBin {int i,n;};
    using Profile=std::vector<FastBin>;
    const int B=C.B,K=rooms.size();
    std::vector<std::vector<Profile>> plans(K);
    std::vector<std::vector<int>> days(K);
    std::vector<int> have(B*B),need(B*B),spare(B*B);
    std::vector<unsigned char> first(B*B);
    for(int d=2;d<B;++d)for(int s=1;s<d;++s)have[d*B+s]=stock[s*B+d];
    int old=0,nodes=0;
    for(int i=0;i<K;++i){
        old+=rooms[i].plan[0].req.value;
        std::vector<unsigned char> seen(B);
        for(const auto& R:rooms[i].plan){
            std::vector<int> x;
            for(auto q:R.jobs){
                const int d=C.e(q.type);assert(1<=q.day&&q.day<d);
                x.push_back(d*B+q.day);seen[d]=1;
            }
            std::sort(x.begin(),x.end());
            Profile profile;
            for(int j=0,k;j<int(x.size());j=k){
                k=j+1;while(k<int(x.size())&&x[k]==x[j])++k;
                profile.push_back({x[j],k-j});
            }
            plans[i].push_back(std::move(profile));
        }
        for(int d=2;d<B;++d)if(seen[d])days[i].push_back(d);
    }
    auto install=[&](const Profile& p,int sign){
        for(auto z:p){need[z.i]+=sign*z.n;assert(need[z.i]>=0);}
    };
    auto fullValue=[&](){
        int v=0;
        for(int d=2;d<B;++d){
            const int b=d*B;int pending=0;
            for(int s=1;s<d;++s){
                pending+=need[b+s];const int z=std::min(pending,have[b+s]);pending-=z;
                v+=z*(d-s+1);
            }
        }
        return v;
    };
    auto refresh=[&](int i){
        for(int d:days[i]){
            const int b=d*B;int pending=0;
            for(int s=1;s<d;++s){
                pending+=need[b+s];const int z=std::min(pending,have[b+s]);pending-=z;
                spare[b+s]=have[b+s]-z;
            }
            first[b+d]=d;
            int s0=d;
            for(int s=d-1;s>=1;--s){if(spare[b+s])s0=s;first[b+s]=s0;}
        }
    };
    auto inserted=[&](const Profile& p){
        ++nodes;int d=0,s=0,left=0,b=0,v=0;
        for(auto z:p){
            const int e=z.i/B,P=z.i%B;
            if(e!=d){d=e;s=left=0;b=z.i-P;}
            if(s<P){s=first[z.i];left=spare[b+s];}
            int c=z.n;
            while(c&&s<d){
                assert(left>0);
                const int a=std::min(c,left);v+=a*(d-s+1);c-=a;left-=a;
                if(!left){s=first[b+s+1];left=spare[b+s];}
            }
        }
        return v;
    };
    const std::vector<int> zero(K);
    auto scoreChoice=[&](const std::vector<int>& p){
        for(int i=0;i<K;++i)install(plans[i][p[i]],1);
        const int v=fullValue();
        for(int i=0;i<K;++i)install(plans[i][p[i]],-1);
        return v;
    };
    auto sweep=[&](int shift,const std::vector<int>& initial){
        auto v=initial;
        for(int i=0;i<K;++i)install(plans[i][v[i]],1);
        for(int j=0;j<K;++j){
            const int i=(shift+j)%K,at=v[i];
            install(plans[i][at],-1);refresh(i);
            int best=inserted(plans[i][at]);
            for(int k=0;k<int(plans[i].size());++k)if(k!=at){
                const int x=inserted(plans[i][k]);
                if(x>best){best=x;v[i]=k;}
            }
            install(plans[i][v[i]],1);
        }
        const int score=fullValue();
        for(int i=0;i<K;++i)install(plans[i][v[i]],-1);
        return std::pair{score,std::move(v)};
    };
    const int fixed=scoreChoice(zero);
    assert(fixed>=old);
    auto strong=std::pair{fixed,zero};
    int one=fixed;
    if(!(ROOM_FAST_COORD23==2&&seed)){
        for(int r=0;r<K;++r){
            if(r>0&&!ROOM_STOCK_PREFIX&&Clock::now()>=stop)break;
            auto q=sweep(r,zero);
            if(r==0)one=q.first;
            if(q.first>strong.first)strong=std::move(q);
        }
    }
    auto best=strong;
    if(seed){
        const int keep=scoreChoice(*seed);
        if(keep>best.first)best={keep,*seed};
    }
    if(ROOM_STOCK_PREFIX||Clock::now()<stop){
        auto q=sweep(0,best.second);
        if(q.first>best.first)best=std::move(q);
    }
    // Exact matching, approximate portfolio selection.
    const bool full=false;
#else
    struct Profile {
        std::vector<std::pair<int,int>> bins;
        std::vector<int> days;
        int alone=0;
    };
    const int B=C.B, K=rooms.size();
    std::vector<std::vector<Profile>> profile(K);
    std::vector<int> need(B*B), have(B*B), dayval(B);
    for(int d=2; d<B; ++d) for(int s=1; s<d; ++s) have[d*B+s]=stock[s*B+d];
    int score=0;
    auto update=[&](const Profile& p, int sign) {
        for(auto [i,x]:p.bins) { need[i]+=sign*x; assert(need[i]>=0); }
        for(int d:p.days) {
            int waiting=0,value=0;
            for(int s=1; s<d; ++s) {
                waiting+=need[d*B+s];
                const int a=std::min(waiting,have[d*B+s]);
                waiting-=a; value+=a*(d-s+1);
            }
            score+=value-dayval[d]; dayval[d]=value;
        }
    };
    int old=0;
    for(int i=0; i<K; ++i) {
        old+=rooms[i].plan[0].req.value;
        for(const auto& R:rooms[i].plan) {
            Profile p;
            std::vector<int> bins;
            for(auto q:R.jobs) {
                const int d=C.e(q.type);
                assert(1<=q.day && q.day<d);
                bins.push_back(d*B+q.day);
            }
            std::sort(bins.begin(),bins.end());
            for(int l=0,r; l<int(bins.size()); l=r) {
                const int bin=bins[l], d=bin/B;
                r=l+1; while(r<int(bins.size()) && bins[r]==bin) ++r;
                p.bins.emplace_back(bin,r-l);
                if(p.days.empty() || p.days.back()!=d) p.days.push_back(d);
            }
            update(p,1); p.alone=score; update(p,-1);
            profile[i].push_back(std::move(p));
        }
    }
    for(int i=0; i<K; ++i) update(profile[i][0],1);
    const int fixed=score;
    assert(fixed>=old);
    for(int i=0; i<K; ++i) update(profile[i][0],-1);
    auto greedy=[&](const std::vector<int>& order) {
        std::vector<int> c(K);
        for(int i=0; i<K; ++i) update(profile[i][0],1);
        for(int i:order) {
            int best=score;
            update(profile[i][0],-1);
            for(int j=1; j<int(profile[i].size()); ++j) {
                update(profile[i][j],1);
                if(score>best) {best=score; c[i]=j;}
                update(profile[i][j],-1);
            }
            update(profile[i][c[i]],1); assert(score==best);
        }
        const int result=score;
        for(int i=0; i<K; ++i) update(profile[i][c[i]],-1);
        assert(score==0);
        return std::pair{result,c};
    };
    std::vector<int> order(K);
    std::iota(order.begin(),order.end(),0);
    auto strong=greedy(order);
    const int one=strong.first;
    const auto order_stop=std::min(stop,Clock::now()+std::chrono::milliseconds(3));
    while(std::next_permutation(order.begin(),order.end())) {
        if(!ROOM_STOCK_PREFIX && Clock::now()>=order_stop) break;
        auto a=greedy(order);
        if(a.first>strong.first) strong=std::move(a);
    }
    auto best=strong;
    std::iota(order.begin(),order.end(),0);
    std::sort(order.begin(),order.end(),[&](int a,int b) {
        return std::pair{profile[a].size(),a}<std::pair{profile[b].size(),b};
    });
    std::vector<int> upper(K+1), idx(K);
    std::vector<std::vector<int>> ids(K);
    for(int j=K-1; j>=0; --j) {
        const int i=order[j];
        auto& z=ids[j];
        z.resize(profile[i].size());
        std::iota(z.begin(),z.end(),0);
        std::sort(z.begin(),z.end(),[&](int a,int b) {
            return std::pair{-profile[i][a].alone,a}<std::pair{-profile[i][b].alone,b};
        });
        upper[j]=upper[j+1]+profile[i][z[0]].alone;
    }
    int nodes=0;
    bool full=true;
    auto dfs=[&](auto&& self,int at)->void {
        if(score+upper[at]<=best.first || !full) return;
        if((nodes++&31)==0 && !ROOM_STOCK_PREFIX && Clock::now()>=stop) {full=false;return;}
        if(at==K) {best={score,idx};return;}
        const int i=order[at];
        for(int j:ids[at]) {
            const auto& p=profile[i][j];
            if(score+p.alone+upper[at+1]<=best.first) break;
            idx[i]=j;
            update(p,1); self(self,at+1); update(p,-1);
            if(!full) return;
        }
    };
    dfs(dfs,0);
    assert(score==0 && best.first>=strong.first);
#endif
    if(guide){*guide=best.second;return;}
    const auto& final=ROOM_STOCK_MODE==1 ? strong : best;
    int changes=0,discarded=0;
    if(ROOM_STOCK_MODE!=3 && final.first>old) {
        std::vector<Task> next;
        std::vector<unsigned char> used(crop.size());
        for(auto a:answer) if(city[a.cell]<0) {next.push_back(a); used[a.crop]=1;}
        std::vector<std::vector<R23Slot>> slots(B);
        for(int i=0; i<K; ++i) {
            changes+=final.second[i]!=0;
            for(auto a:rooms[i].plan[final.second[i]].jobs) slots[C.e(a.type)].push_back(a);
        }
        int points=0;
        for(int d=2; d<B; ++d) {
            auto& q=slots[d];
            std::sort(q.begin(),q.end(),[](auto a,auto b){
                return std::pair{a.day,a.cell}<std::pair{b.day,b.cell};
            });
            int s=1,at=0;
            for(auto x:q) {
                if(s<x.day) {s=x.day; at=0;}
                bool done=false;
                for(; s<d; ++s,at=0) {
                    const auto& g=C.ids[s*B+d];
                    while(at<int(g.size()) && used[g[at]]) ++at;
                    if(at==int(g.size())) continue;
                    const int j=g[at++];
                    used[j]=1;
                    next.push_back({j,x.cell,x.day});
                    points+=d-s+1;
                    done=true;
                    break;
                }
                discarded+=!done;
            }
        }
        assert(points==final.first && gate_lns::exact_valid(root,t,crop,adj,next));
        answer=std::move(next);
    }
#ifdef AHC023_ROOM_AUDIT
    std::cerr<<"SOFTROOM "<<K<<' '<<old<<' '<<fixed<<' '<<one<<' '<<strong.first<<' '<<best.first<<' '
        <<nodes<<' '<<full<<' '<<changes<<' '<<discarded<<' '
        <<std::chrono::duration_cast<std::chrono::microseconds>(Clock::now()-begin).count()<<'\n';
#endif
}


struct RoomRemainder23 {
    int B;
    std::vector<int> left;
    std::vector<unsigned char> next;
    RoomRemainder23(int B,const std::vector<int>& stock,const std::vector<int>& demand)
        : B(B),left(B*B),next(B*B) {
        for(int d=2;d<B;++d){
            const int b=d*B;int pending=0;
            for(int s=1;s<d;++s){
                pending+=demand[b+s];
                const int n=stock[s*B+d],used=std::min(pending,n);
                pending-=used;left[b+s]=n-used;
            }
            int f=d;next[b+d]=d;
            for(int s=d-1;s>=1;--s){if(left[b+s])f=s;next[b+s]=f;}
        }
    }
    int peek(int d,int p) const {return next[d*B+p];}
    void insert(int d,int p){
        assert(1<=p&&p<d);
        const int b=d*B,s=peek(d,p);
        if(s==d)return;
        assert(left[b+s]>0);
        if(--left[b+s]==0){
            const unsigned char v=next[b+s+1];
            for(int k=s;k>=1&&next[b+k]==s;--k)next[b+k]=v;
        }
    }
    int gain(const Calendar23& C,const R23Plan& q) const {
        std::vector<int> jobs;
        jobs.reserve(q.jobs.size());
        for(auto j:q.jobs)jobs.push_back(C.e(j.type)*B+j.day);
        std::sort(jobs.begin(),jobs.end());
        int d=0,s=0,b=0,n=0,v=0;
        for(int j:jobs){
            const int e=j/B,p=j%B;
            if(e!=d){d=e;s=0;b=j-p;n=0;}
            if(s<p){s=next[j];n=left[b+s];}
            if(s>=d)continue;
            assert(n>0);
            v+=d-s+1;
            if(--n==0){s=next[b+s+1];n=left[b+s];}
        }
        return v;
    }
};

static std::vector<R23Slot> laneMarginal23(const Calendar23& C,int cell,int lo,int hi,
           const Phases& up,const Phases& down,const RoomRemainder23& draft,
           const std::vector<int>& available,int price) {
    if(lo>hi)return {};
    int latest[101]{},dp[101]{},selected[101]{},start[101]{};
    int last=0,childP=0,childH=0;
    for(int p=lo;p<=hi;++p){if(!up.plant.has(p))last=p;latest[p]=last;}
    for(int d=1;d<=hi;++d){
        if(down.plant.has(d))childP=d;
        if(d>=lo){
            selected[d]=-1;dp[d]=dp[d-1];
            if(!up.harvest.has(d)){
                const int lower=std::max({lo,childP,childH+1});
                for(int seed:C.ends[d]){
                    if(!available[seed])continue;
                    const int p=latest[C.s(seed)];
                    if(p<lower||p>=d)continue;
                    const int take=draft.peek(d,p);
                    if(take>=d)continue;
                    const int label=take*C.B+d;
                    const int val=dp[p-1]+64*(d-take+1)-price/(1+available[label]);
                    if(val>dp[d]||(val==dp[d]&&selected[d]>=0&&p>start[d])){
                        dp[d]=val;selected[d]=label;start[d]=p;
                    }
                }
            }
        }
        if(down.harvest.has(d))childH=d;
    }
    std::vector<R23Slot> out;
    for(int d=hi;d>=lo;){
        if(selected[d]<0){--d;continue;}
        out.push_back({selected[d],cell,start[d]});
        d=start[d]-1;
    }
    std::reverse(out.begin(),out.end());return out;
}

static void room_run(int start,int k,int t,const std::vector<Crop>& crop,
                     const std::vector<int>& parent,const std::vector<std::vector<int>>& child,
                     const std::vector<int>& order,const std::vector<std::vector<int>>& adj,
                     std::vector<Task>& answer,Clock::time_point full){
    const auto begin=Clock::now();
    auto stop=ROOM_STOCK_PREFIX?Clock::time_point::max():std::min(full-std::chrono::milliseconds(800),begin+std::chrono::milliseconds(48));
    if(Clock::now()+std::chrono::milliseconds(4)>=stop)return;
    Calendar23 C(t,crop);
    const int n=parent.size();
    std::vector<std::vector<R23Slot>> original(n);
    std::vector<Phases> fixed(n),sub(n);
    std::vector<int> roomSize(n,1),value(n),city(n,-1),where(crop.size(),-1);
    for(auto [id,v,p]:answer){
        original[v].push_back({C.type[id],v,p});where[id]=v;
        value[v]+=C.value(C.type[id]);
        sub[v].plant.set(p);sub[v].harvest.set(crop[id].end);
    }
    for(int v:order)fixed[v]=C.closed(original[v]);
    for(auto v=order.rbegin();v!=order.rend();++v)for(int u:child[*v]){
        roomSize[*v]+=roomSize[u];value[*v]+=value[u];sub[*v].merge(sub[u]);
    }
    auto external=[&](int v){
        Phases seen;
        for(int a=parent[v];a>=0;a=parent[a])seen.merge(fixed[a]);
        return seen;
    };
    std::vector<std::tuple<float,int>> rank;
    for(int v:order)if(v!=start&&roomSize[v]>=3&&roomSize[v]<=9){
        Phases p=external(v);
        int active=0;
        for(int d=1;d<=t;++d)active+=!p.plant.has(d)&&!p.harvest.has(d);
        float slack=0.65f*active-0.75f*value[v]/roomSize[v]+2.f*roomSize[v];
        rank.emplace_back(-slack,v);
    }
    std::sort(rank.begin(),rank.end());
    std::vector<Room23> room;
    for(auto [sc,v]:rank){
        if(room.size()>=size_t(k))break;
        if(city[v]>=0)continue;
        std::vector<int> cells{v};
        bool overlap=false;
        for(size_t j=0;j<cells.size();++j)for(int u:child[cells[j]]){
            overlap|=city[u]>=0;cells.push_back(u);
        }
        if(overlap)continue;
        for(int u:cells)city[u]=room.size();
        Room23 R;R.door=v;R.nodes=std::move(cells);R.outside=external(v);
        room.push_back(std::move(R));
    }
    if(room.size()<2)return;
    std::vector<int> available(C.B*C.B);
    for(int j=0;j<int(where.size());++j)if(where[j]<0||city[where[j]]>=0){
        ++available[C.type[j]];
    }
    int pres=0,tried=0,distinct=0;
    for(auto& R:room){
        std::vector<R23Slot> old;
        for(int u:R.nodes)old.insert(old.end(),original[u].begin(),original[u].end());
        R.plan.push_back(C.package(std::move(old)));pres+=R.plan[0].req.value;
    }
    auto expand=[&](Room23& R,const RoomRemainder23* external){
        if(Clock::now()+std::chrono::milliseconds(1)>=stop)return;
        const int v=R.door;
        auto generate=[&](std::vector<R23Slot> door,int price,int order_mode){
            ++tried;
            std::vector<int> stock;
            std::optional<RoomRemainder23> draft;
            if(external)draft.emplace(*external);else stock=available;
            std::vector<std::vector<R23Slot>> fresh(n);
            std::vector<Phases> closed(n),tasks(n);
            auto take=[&](int v,const std::vector<R23Slot>& z){
                for(auto c:z){
                    if(external)draft->insert(C.e(c.type),c.day);
                    else {if(stock[c.type]==0)return false;--stock[c.type];}
                }
                fresh[v].insert(fresh[v].end(),z.begin(),z.end());
                std::sort(fresh[v].begin(),fresh[v].end(),[](auto a,auto b){return a.day<b.day;});
                closed[v]=C.closed(fresh[v]);
                for(auto q:z){tasks[v].plant.set(q.day);tasks[v].harvest.set(C.e(q.type));}
                return true;
            };
            if(!take(v,door))return;
            auto cells=R.nodes;
            if(order_mode==1)std::reverse(cells.begin()+1,cells.end());
            else{
                // Reorder *only* equal depth: a descendant is still packed
                // before an ancestor so that its work is in the latter's mask.
                std::vector<int> depth(n);
                for(size_t i=1;i<cells.size();++i)depth[cells[i]]=depth[parent[cells[i]]]+1;
                std::sort(cells.begin()+1,cells.end(),[&](int a,int b){
                    if(depth[a]!=depth[b])return depth[a]>depth[b];
                    return order_mode==2?a<b:a>b;
                });
            }
            for(size_t i=1;i<cells.size();++i){
                int a=cells[i];Phases hold=R.outside;
                for(int u=parent[a];city[u]==city[a];u=parent[u])hold.merge(closed[u]);
                for(int c:child[a])tasks[a].merge(tasks[c]);
                auto P=external?laneMarginal23(C,a,1,t,hold,tasks[a],*draft,available,price):C.lane(a,1,t,hold,tasks[a],stock,available,price);
                bool ok=take(a,P);assert(ok);
            }
            for(int c:child[v])tasks[v].merge(tasks[c]);
            // Fill genuinely uncovered time segments on the door too.
            std::sort(door.begin(),door.end(),[](auto a,auto b){return a.day<b.day;});
            int l=1;
            for(size_t j=0;j<=door.size();++j){
                int r=j<door.size()?door[j].day-1:t;
                auto P=external?laneMarginal23(C,v,l,r,R.outside,tasks[v],*draft,available,price):C.lane(v,l,r,R.outside,tasks[v],stock,available,price);
                bool ok=take(v,P);assert(ok);
                if(j<door.size())l=C.e(door[j].type)+1;
            }
            std::vector<R23Slot> P;
            for(int u:R.nodes)P.insert(P.end(),fresh[u].begin(),fresh[u].end());
            auto q=C.package(std::move(P));
            if(q.req.value<=0)return;
            if(std::none_of(R.plan.begin(),R.plan.end(),[&](const auto& z){return z.signature==q.signature;})){
                ++distinct;R.plan.push_back(std::move(q));
            }
        };
        generate({},0,1);
        generate({},88,2);
        generate(original[v],0,0);
        std::array<std::vector<std::tuple<float,int,int>>,4> times;
        Phases ch;
        for(int u:child[v])ch.merge(sub[u]);
        int last=0,latest[101]{},bp[101]{},bh[101]{};
        for(int d=1;d<=t;++d){
            if(!R.outside.plant.has(d))last=d;
            latest[d]=last;
            bp[d]=bp[d-1]+ch.plant.has(d);bh[d]=bh[d-1]+ch.harvest.has(d);
        }
        for(int e=1;e<=t;++e)if(!R.outside.harvest.has(e))for(int x:C.ends[e]){
            int p=latest[C.s(x)];
            if(p<=0||available[x]==0||C.value(x)<5)continue;
            int impact=bp[e]-bp[p]+bh[e-1]-bh[p-1];
            int band=std::min(3,(p-1)*4/t);
            float z=C.value(x)-1.8f*impact+.42f*std::min(roomSize[v],available[x]);
            times[band].emplace_back(-z,x,p);
        }
        for(auto& z:times){
            std::sort(z.begin(),z.end());
            for(int i=0;i<std::min(int(z.size()),2);++i){
                if(Clock::now()+std::chrono::milliseconds(1)>=stop)break;
                auto [s,x,p]=z[i];
                generate({{x,v,p}},i?84:0,i?2:0);
            }
        }
        auto P=C.lane(v,1,t,R.outside,{},available,available,0);
        if(!P.empty()&&Clock::now()+std::chrono::milliseconds(1)<stop)generate(std::move(P),48,1);
    };
    for(auto& R:room)expand(R,nullptr);
    std::vector<int> guide;
    room_soft23(begin,stop,start,t,C,room,city,available,crop,adj,answer,&guide);
    if(!ROOM_STOCK_PREFIX)stop=std::min(full-std::chrono::milliseconds(800),
                                      begin+std::chrono::milliseconds(80));
    const int B=C.B,m=room.size();
    std::vector<int> allDraft(B*B),emptyDraft(B*B);
    for(int i=0;i<m;++i)for(auto j:room[i].plan[guide[i]].jobs)++allDraft[C.e(j.type)*B+j.day];
    auto geometry=[&](const R23Plan& q){
        std::vector<std::tuple<int,int,int>> signature;
        for(auto j:q.jobs)signature.emplace_back(j.cell,j.day,C.e(j.type));
        std::sort(signature.begin(),signature.end());return signature;
    };
    const RoomRemainder23 emptySpare(B,available,emptyDraft);
    int useConditional=ROOM_COND_MODE;
    if(ROOM_STOCK_PREFIX)
        if(const char* s=std::getenv("ROOM_COLUMN_POLICY"))useConditional=(s[0]=='1');
    int added=0,areas=0;
    for(int i=0;i<m;++i){
        if(!ROOM_STOCK_PREFIX&&Clock::now()+std::chrono::milliseconds(4)>=stop)break;
        auto& R=room[i];
        const int prior=R.plan.size();
        auto outer=allDraft;
        for(auto j:R.plan[guide[i]].jobs)--outer[C.e(j.type)*B+j.day];
        const RoomRemainder23 outerSpare(B,available,outer);
        auto extra=[&](const RoomRemainder23& init){
            expand(R,&init);
            std::set<std::vector<std::tuple<int,int,int>>> seen;
            for(int j=0;j<prior;++j)seen.insert(geometry(R.plan[j]));
            std::vector<std::pair<int,int>> ranked;
            for(int j=prior;j<int(R.plan.size());++j)ranked.emplace_back(-outerSpare.gain(C,R.plan[j]),j);
            std::sort(ranked.begin(),ranked.end());
            std::vector<R23Plan> picks;
            for(auto [score,j]:ranked){
                if(!seen.insert(geometry(R.plan[j])).second)continue;
                picks.push_back(std::move(R.plan[j]));
                if(picks.size()==2)break;
            }
            R.plan.resize(prior);return picks;
        };
        auto conditional=extra(outerSpare);
        auto independent=extra(emptySpare);
        int n=std::min(conditional.size(),independent.size());
        auto& picked=useConditional?conditional:independent;
        added+=n;areas+=n>0;
        for(int j=0;j<n;++j)R.plan.push_back(std::move(picked[j]));
    }
#ifdef AHC023_ROOM_AUDIT
    std::cerr<<"COLUMNS "<<added<<' '<<areas<<'\n';
#endif
    room_soft23(begin,stop,start,t,C,room,city,available,crop,adj,answer,nullptr,&guide);
    return;
    std::vector<std::vector<Bundle>> offers;
    for(auto& R:room){
        std::vector<Bundle> m;
        for(auto& P:R.plan)m.push_back(P.req);
        offers.push_back(std::move(m));
    }
    auto seq=ahc_choice_stock::sequential(offers,available);
    auto opt=ahc_choice_stock::exact(offers,available,[&](){return Clock::now()<stop;});
    assert(opt.value>=seq.value&&seq.value>=pres);
    const auto& c=ROOM_STOCK_MODE==1?seq:opt;
    int chang=0,not_stock=0,sheets=0;
    std::vector<int> blind(C.B*C.B);
    for(const auto& z:offers){
        const auto& b=*std::max_element(z.begin(),z.end(),[](const auto& a,const auto& b){return a.value<b.value;});
        for(auto [i,n]:b.stock)blind[i]+=n;
        sheets+=z.size();
    }
    for(int i=0;i<int(blind.size());++i)not_stock+=blind[i]>available[i];
    if(ROOM_STOCK_MODE!=3&&c.value>pres){
        std::vector<Task> next;
        std::vector<unsigned char> taken(crop.size());
        for(auto a:answer)if(city[a.cell]<0||c.chosen[city[a.cell]]==0)next.push_back(a),taken[a.crop]=1;
        std::vector<int> last(C.B*C.B);
        for(int i=0;i<int(room.size());++i)if(c.chosen[i]){
            ++chang;
            for(auto u:room[i].plan[c.chosen[i]].jobs){
                int& x=last[u.type];const auto& ids=C.ids[u.type];
                while(x<int(ids.size())&&taken[ids[x]])++x;
                assert(x<int(ids.size()));taken[ids[x]]=1;next.push_back({ids[x++],u.cell,u.day});
            }
        }
        assert(gate_lns::exact_valid(start,t,crop,adj,next));
        answer=std::move(next);
    }
#ifdef AHC023_ROOM_AUDIT
    std::cerr<<"ROOM "<<room.size()<<' '<<sheets<<' '<<tried<<' '<<distinct<<' '<<not_stock<<' '
             <<pres<<' '<<seq.value<<' '<<opt.value<<' '<<opt.visits<<' '<<opt.refused<<' '<<opt.complete<<' '
             <<chang<<' '<<std::chrono::duration_cast<std::chrono::microseconds>(Clock::now()-begin).count()<<'\n';
#endif
}
} // namespace room_stock023

#ifndef AHC023_GATE_TEST_ONLY
int main() {
    if(const char* type=std::getenv("ROOM_STOCK_PILOT"))ROOM_STOCK_MODE=std::atoi(type);
    if(ROOM_STOCK_MODE<0||ROOM_STOCK_MODE>3)return 7;
    std::ios::sync_with_stdio(false); std::cin.tie(nullptr);
    const auto stop=gate_lns::Clock::now()+std::chrono::milliseconds(A23_TOTAL);
    int t,h,w,entrance_row;
    if(!(std::cin>>t>>h>>w>>entrance_row)) return 1;
    const int n=h*w, root=entrance_row*w;
    std::vector<std::vector<int>> adj(n);
    auto join=[&](int a,int b){adj[a].push_back(b);adj[b].push_back(a);};
    for(int r=0;r+1<h;++r) {
        std::string s; std::cin>>s;
        for(int c=0;c<w;++c) if(s[c]=='0') join(r*w+c,(r+1)*w+c);
    }
    for(int r=0;r<h;++r) {
        std::string s;std::cin>>s;
        for(int c=0;c+1<w;++c) if(s[c]=='0') join(r*w+c,r*w+c+1);
    }
    int k;std::cin>>k;
    std::vector<Crop> crops(k);
    CalendarIntervalPacking pack(t);
    for(int i=0;i<k;++i) {
        auto& s=crops[i];std::cin>>s.start>>s.end;
        pack.add(i,s.start,s.end,s.end-s.start+1);
    }
    std::vector<int> dist(n,-1),order{root};
    dist[root]=0;
    for(std::size_t i=0;i<order.size();++i) for(int a:adj[order[i]]) if(dist[a]<0) {
        dist[a]=dist[order[i]]+1;
        order.push_back(a);
    }
    // For each BFS layer, use as few of the preceding layer's cells as
    // parents as possible by a greedy cover. More leaves remain plantable.
    std::vector<std::vector<int>> layers(dist[order.back()]+1), children(n);
    std::vector<int> parent(n,-1);
    for(int i:order) layers[dist[i]].push_back(i);
    for(int d=int(layers.size())-1;d>0;--d) {
        int left=layers[d].size();
        while(left) {
            int best=-1,gain=0;
            for(int v:layers[d-1]) {
                int cnt=0;
                for(int u:adj[v]) cnt+=dist[u]==d&&parent[u]<0;
                if(cnt>gain) best=v,gain=cnt;
            }
            if(best<0) return 1;
            for(int u:adj[best]) if(dist[u]==d&&parent[u]<0) {
                children[best].push_back(u);parent[u]=best;--left;
            }
        }
    }
    std::vector<unsigned char> used(k),empty(t+1);
    std::vector<std::vector<unsigned char>> events(n,empty);
    std::vector<Task> result;
#ifdef AHC023_PHASE_WINDOWS
    std::vector<std::vector<unsigned char>> planting(n,empty), harvesting(n,empty);
    auto assign=[&](int cell,const std::vector<unsigned char>& blackout,auto allowed) {
        auto plan=pack.best(blackout,[&](int job){return !used[job]&&allowed(job);});
#else
    auto assign=[&](int cell,const std::vector<unsigned char>& blackout) {
        auto plan=pack.best(blackout,[&](int job){return !used[job];});
#endif
        for(int job:plan.jobs) {
            used[job]=1;
            result.push_back({job,cell,crops[job].start});
            events[cell][crops[job].start]=1;
            events[cell][crops[job].end]=1;
#ifdef AHC023_PHASE_WINDOWS
            planting[cell][crops[job].start]=1;
            harvesting[cell][crops[job].end]=1;
#endif
        }
    };
#if A23_LEAF_FLOW
    {
        std::vector<ParallelIntervalJob> jobs;std::vector<int> cells;
        jobs.reserve(crops.size());
        for(const auto& x:crops)jobs.push_back({x.start,x.end,x.end-x.start+1});
        for(auto it=order.rbegin();it!=order.rend();++it)if(*it!=root&&children[*it].empty())cells.push_back(*it);
        if(!cells.empty()){
            auto assignment=pack_parallel_intervals(t,cells.size(),jobs);
            for(int i=0;i<int(cells.size());++i)for(int job:assignment[i]){
                used[job]=1;
                result.push_back({job,cells[i],crops[job].start});
            }
        }
    }
#else
    for(auto it=order.rbegin();it!=order.rend();++it) {
        int cell=*it;
        if(cell!=root&&children[cell].empty()) {
#ifdef AHC023_PHASE_WINDOWS
            assign(cell,empty,[](int){return true;});
#else
            assign(cell,empty);
#endif
        }
    }
#endif
    if constexpr(A23_ALIGN>0||A23_LEAF_FLOW){
        if constexpr(A23_ALIGN>0){
            auto layer=gate_lns::alignLeafCalendars(order,parent,children,crops,root,t,result,
                gate_lns::Clock::now()+std::chrono::milliseconds(A23_ALIGN),A23_ALIGN_MODE,A23_FX_ALIGN);
            std::cerr<<"align_attempt="<<layer.tried<<" align_kept="<<layer.kept
                <<" align_start="<<layer.objective0<<" align_end="<<layer.objective<<" align_leaves="<<layer.leaves<<' ';
        }
        for(int v:order)if(children[v].empty()){
            std::fill(events[v].begin(),events[v].end(),0);
#ifdef AHC023_PHASE_WINDOWS
            std::fill(planting[v].begin(),planting[v].end(),0);
            std::fill(harvesting[v].begin(),harvesting[v].end(),0);
#endif
        }
        for(auto [job,v,d]:result){
            const int e=crops[job].end;
            events[v][d]=events[v][e]=1;
#ifdef AHC023_PHASE_WINDOWS
            planting[v][d]=harvesting[v][e]=1;
#endif
        }
    }
#ifndef AHC023_STATIC_LEAVES
    for(auto it=order.rbegin();it!=order.rend();++it) {
        int cell=*it;
        if(cell==root||children[cell].empty()) continue;
#ifdef AHC023_PHASE_WINDOWS
        for(int child:children[cell]) for(int d=1;d<=t;++d) {
            planting[cell][d]|=planting[child][d];
            harvesting[cell][d]|=harvesting[child][d];
        }
        std::vector<int> plant_prefix(t+1), harvest_prefix(t+1);
        for(int d=1;d<=t;++d) {
            plant_prefix[d]=plant_prefix[d-1]+planting[cell][d];
            harvest_prefix[d]=harvest_prefix[d-1]+harvesting[cell][d];
        }
        // Same-phase ties are schedulable: descendants plant before the
        // ancestor; the ancestor harvests before descendants. In the opposite
        // phases the ancestor still has a crop, so those are blocked.
        assign(cell,empty,[&](int job) {
            const auto [s,e]=crops[job];
            return plant_prefix[e]==plant_prefix[s] &&
                   harvest_prefix[e-1]==harvest_prefix[s-1];
        });
#else
        auto descendant=empty;
        for(int child:children[cell]) for(int d=1;d<=t;++d)
            descendant[d]|=events[child][d];
        events[cell]=descendant;
        assign(cell,descendant);
#endif
    }
#endif
#if defined(AHC023_SIBLING_FLOW) && defined(AHC023_PHASE_WINDOWS)
    // Freeze all interior schedules and every leaf outside this sibling set.
    // Sibling leaves have precisely the same tree-ancestor path; their
    // access phase masks are identical and their intervals interchangeable.
    std::vector<std::vector<Task>> by_cell(n);
    for(auto task:result) by_cell[task.cell].push_back(task);
    for(int branch:order) {
        std::vector<int> leaves;
        for(int child:children[branch])
            if(children[child].empty()) leaves.push_back(child);
        if(leaves.size()<2) continue;
        auto plant_block=empty,harvest_block=empty;
        for(int v=branch;v>=0;v=parent[v]) for(auto task:by_cell[v]) {
            int end=crops[task.crop].end;
            for(int d=task.start+1; d<=end; ++d) plant_block[d]=1;
            for(int d=task.start; d<end; ++d) harvest_block[d]=1;
        }
        std::vector<int> latest(t+1);
        for(int d=1;d<=t;++d) latest[d]=plant_block[d]?latest[d-1]:d;
        int before=0;
        for(int cell:leaves) for(auto task:by_cell[cell]) {
            const auto [s,e]=crops[task.crop];
            before+=e-s+1;
            used[task.crop]=0;
        }
        std::vector<ParallelIntervalJob> jobs;
        std::vector<int> job_ids;
        for(int j=0;j<k;++j) if(!used[j]) {
            const auto [s,e]=crops[j];
            if(latest[s] && !harvest_block[e]) {
                jobs.push_back({latest[s],e,e-s+1});
                job_ids.push_back(j);
            }
        }
        auto plan=pack_parallel_intervals(t,leaves.size(),jobs);
        int after=0;
        for(const auto& lane:plan) for(int j:lane) after+=jobs[j].weight;
        if(after>before) for(int i=0;i<int(leaves.size());++i) {
            auto& lane=by_cell[leaves[i]];
            lane.clear();
            for(int j:plan[i]) lane.push_back({job_ids[j],leaves[i],jobs[j].start});
        }
        for(int cell:leaves) for(auto task:by_cell[cell]) used[task.crop]=1;
    }
    result.clear();
    for(const auto& lane:by_cell) for(auto task:lane) result.push_back(task);
#endif
    if(ROOM_STOCK_MODE>0)
      room_stock023::room_run(root,4,t,crops,parent,children,order,adj,result,stop);
    if constexpr(ROOM_STOCK_PREFIX){
        std::cout<<result.size()<<'\n';
        for(auto [crop,cell,start]:result)std::cout<<crop+1<<' '<<cell/w<<' '<<cell%w<<' '<<start<<'\n';
        return 0;
    }
    gate_lns::Diagnostic diag;
    if constexpr(AHC023_GATE_POLICY!=0)
        diag=gate_lns::improve(root,t,crops,parent,children,order,adj,result,stop);
    else {
        for(auto q:result)diag.initial+=crops[q.crop].end-crops[q.crop].start+1;
        diag.shared=diag.raw=diag.initial;
    }
#ifdef AHC023_GATE_DIAGNOSTICS
    std::cerr << "GATE " << diag.initial << ' ' << diag.shared << ' ' << diag.raw
        << ' ' << diag.fallback << ' ' << diag.singles << ' ' << diag.single_accept
        << ' ' << diag.tried << ' ' << diag.built << ' ' << diag.usable
        << ' ' << diag.accepted << ' ' << diag.jointGain << ' ' << diag.opened << '\n';
#endif
    std::cerr<<"area="<<diag.raw<<'\n';
    std::cout<<result.size()<<'\n';
    for(auto [crop,cell,start]:result)
        std::cout<<crop+1<<' '<<cell/w<<' '<<cell%w<<' '<<start<<'\n';
}
#endif
