#ifndef COMPACT_PLANT
#define COMPACT_PLANT 0
#endif
#ifndef BOUNDARY_SHARE
#define BOUNDARY_SHARE 0
#endif
#ifndef BOUNDARY_MS
#define BOUNDARY_MS 0
#endif
#ifndef BOUNDARY_WINDOW
#define BOUNDARY_WINDOW 20
#endif
#ifndef BOUNDARY_SIZE
#define BOUNDARY_SIZE 12
#endif
#ifndef BOUNDARY_ARMS
#define BOUNDARY_ARMS 2
#endif
#ifndef AHC023_BUDGET
#define AHC023_BUDGET 1700
#endif
#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <cstdint>
#include <vector>
#include <utility>
namespace boundary {
using Bits=std::uint64_t;
inline Bits bit(int x){return Bits(1)<<x;}
// At most 20 cells in a connected grid region, with at most 42 outward
// incidences and one additional root component. Local cells and open outside
// components sharing a border fit in one word.
struct Frame {
    std::array<Bits,64> to{};
    Bits wall=0,demand=0,live=0,bad=0;
    int count=0,root=-1;
    bool ok=true;
    void init(const std::vector<std::vector<int>>& graph,int start,
            const std::vector<int>& region,const std::vector<int>& local,
            const std::vector<unsigned char>& closed,const std::vector<unsigned char>& required,int* project=nullptr) {
        count=region.size();root=local[start];ok=true;
        to.fill(0);wall=demand=0;
        if(project)std::fill_n(project,graph.size(),-1);
        for(int i=0;i<count;++i){
            int u=region[i];if(project)project[u]=i;
            if(closed[u])wall|=bit(i);
            if(required[u])demand|=bit(i);
            for(int v:graph[u])if(local[v]>=0)to[i]|=bit(local[v]);
        }
        int n=graph.size();
        unsigned char visit[512]{};
        int q[512];
        assert(n<=512&&count<=20);
        for(int u=0;u<n;++u){
            if(local[u]>=0||closed[u]||visit[u])continue;
            bool isRoot=false,target=false;
            Bits ports=0;int tail=1;visit[u]=1;q[0]=u;
            for(int i=0;i<tail;++i){
                int v=q[i];
                isRoot|=(v==start);
                target|=required[v];
                for(int w:graph[v]){
                    if(local[w]>=0)ports|=bit(local[w]);
                    else if(!closed[w]&&!visit[w])visit[w]=1,q[tail++]=w;
                }
            }
            if(!ports&&!isRoot){
                if(target)ok=false; // a required exterior component has no route to the root
                continue;
            }
            assert(count<64);
            int v=count++;
            if(project)for(int i=0;i<tail;++i)project[q[i]]=v;
            if(isRoot)root=v;
            if(target)demand|=bit(v);
            to[v]=ports;
            for(;ports;ports&=ports-1)to[std::countr_zero(ports)]|=bit(v);
        }
    }
    void retarget(const std::vector<unsigned char>& required,const int* project){
        demand=0;ok=true;
        for(int i=0;i<(int)required.size();++i)if(required[i]){
            if(project[i]<0)ok=false;
            else demand|=bit(project[i]);
        }
    }
    std::pair<int,int> both(int v,int parent,int* seen,int* low,int& stamp,Frame& other){
        seen[v]=low[v]=++stamp;live|=bit(v);
        int a=(demand&bit(v))!=0,b=(other.demand&bit(v))!=0;
        if(a)bad|=bit(v);
        if(b)other.bad|=bit(v);
        Bits next=to[v]&~wall;
        while(next){
            int u=std::countr_zero(next);next&=next-1;
            if(u==parent)continue;
            if(seen[u]){low[v]=std::min(low[v],seen[u]);continue;}
            const auto [v0,v1]=both(u,v,seen,low,stamp,other);
            low[v]=std::min(low[v],low[u]);
            if(low[u]>=seen[v]){
                if(v0)bad|=bit(v);
                if(v1)other.bad|=bit(v);
            }
            a+=v0;b+=v1;
        }
        return {a,b};
    }
    void refreshPair(Frame& other){
        assert(root==other.root&&wall==other.wall);
        live=bad=other.live=other.bad=0;
        if(root<0||(wall&bit(root)))return;
        int seen[64]{},low[64],stamp=0;
        both(root,-1,seen,low,stamp,other);
        other.live=live;
    }
    int dfs(int v,int parent,int* seen,int* low,int& stamp){
        seen[v]=low[v]=++stamp;live|=bit(v);
        int k=(demand&bit(v))!=0;
        if(k)bad|=bit(v);
        Bits next=to[v]&~wall;
        while(next){
            int u=std::countr_zero(next);next&=next-1;
            if(u==parent)continue;
            if(seen[u]){low[v]=std::min(low[v],seen[u]);continue;}
            const int targets=dfs(u,v,seen,low,stamp);
            low[v]=std::min(low[v],low[u]);
            if(targets&&low[u]>=seen[v])bad|=bit(v);
            k+=targets;
        }
        return k;
    }
    void refresh(){
        live=bad=0;
        if(root<0||(wall&bit(root)))return;
        int seen[64]{},low[64],stamp=0;
        dfs(root,-1,seen,low,stamp);
    }
    bool valid()const{return ok&&!(demand&~live);}
};
}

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
#ifdef AHC023_SIBLING_FLOW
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
public:
    CalendarPicker(int t,const vector<Crop>& crop):crop(crop),t(t),byEnd(t+1),byType(t+1){
        for(int i=0;i<int(crop.size());++i)byEnd[crop[i].end].push_back(i);
        if constexpr(FAST_PICKER){
            vector<vector<vector<int>>> pool(t+1,vector<vector<int>>(t+1));
            for(int i=0;i<int(crop.size());++i)pool[crop[i].end][crop[i].start].push_back(i);
            for(int e=1;e<=t;++e)for(int s=1;s<=e;++s)if(!pool[e][s].empty())
                byType[e].emplace_back(s,move(pool[e][s]));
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
        int lastPlant=0,lastHarvest=0;
        for(int d=1;d<=hi;++d) {
            if(child.plant.has(d))lastPlant=d;
            if(d>=lo) {
                dp[d]=dp[d-1];take[d]=-1;
                if(!ancestor.harvest.has(d)) {
                    const int threshold=max({lo,lastPlant,lastHarvest+1});
                    if constexpr(FAST_PICKER){
                        for(auto& [s,group]:byType[d]){
                            const int p=latest[s];
                            if(p<threshold)continue;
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
        for(auto x:lane[v])owner[x.id]=-1;
        lane[v]=std::move(next);
        for(auto x:lane[v]){
            assert(owner[x.id]<0);
            owner[x.id]=v;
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
        auto [value,next]=fit(v,1,t,true);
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
        if(lane[v].empty() || subLeaves[v].empty())return false;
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
struct LocalMeter {
    int tries=0,accepted=0,gain=0,frames=0,proposals=0,cleared=0,alternates=0,unsafe=0;
    int scans=0,orders=0,rollback=0,legal_checks=0;
};
struct LocalCalendar {
    const vector<Crop>& crop;
    const vector<vector<pair<int,vector<int>>>>& types;
    vector<boundary::Frame> f[2];
    vector<vector<Slot>> lanes;
    vector<unsigned char> used;
    int a=0,b=0,removed=0,gained=0,deleted=0;
    explicit LocalCalendar(const vector<Crop>& crop,const vector<vector<pair<int,vector<int>>>>& types)
        :crop(crop),types(types){}
    void paint(int v,Slot slot,int add){
        const int e=crop[slot.id].end,p=slot.p;
        const auto z=boundary::bit(v);
        assert(a<=p&&e<=b&&used[slot.id]!=add);
        used[slot.id]=add;
        auto mark=[&](boundary::Bits& x){assert(bool(x&z)!=add);if(add)x|=z;else x&=~z;};
        mark(f[0][p-a].demand);
        mark(f[1][e-a].demand);
        for(int d=p+1;d<=e;++d)mark(f[0][d-a].wall);
        for(int d=p;d<e;++d)mark(f[1][d-a].wall);
    }
    void refresh(int l,int r){
        if constexpr(BOUNDARY_SHARE){
            if(l==a)f[0][0].refresh();
            for(int d=max(a,l-1);d<=min(b-1,r);++d)f[1][d-a].refreshPair(f[0][d+1-a]);
            if(r==b)f[1][b-a].refresh();
        }else for(int k=0;k<2;++k)for(int d=l;d<=r;++d)f[k][d-a].refresh();
    }
    bool valid()const{
        for(int k=0;k<2;++k)for(auto& frame:f[k])if(!frame.valid())return false;
        return true;
    }
    pair<int,vector<Slot>> propose(int v,LocalMeter& o)const{
        ++o.proposals;
        int latest[LAST+1]{},dp[LAST+1]{},take[LAST+1],at[LAST+1],active[LAST+1]{};
        const auto z=boundary::bit(v);
        for(auto s:lanes[v]){
            int l=max(a,s.p),r=min(b,crop[s.id].end);
            if(l<=r)fill(active+l,active+r+1,1);
        }
        int firstAllowed=a,lastPlant=0,lastHarvest=0;
        for(int d=a;d<=b;++d)
            latest[d]=!active[d]&&(f[0][d-a].live&z)?d:latest[d-1];
        for(int e=a;e<=b;++e){
            dp[e]=dp[e-1];take[e]=-1;
            if(active[e])firstAllowed=e+1;
            if(f[0][e-a].bad&z)lastPlant=e;
            const int need=max({firstAllowed,lastPlant,lastHarvest+1});
            if(!active[e]&&(f[1][e-a].live&z)&&latest[e-1]>=need){
                for(auto& [s,g]:types[e]){
                    if(s<a)continue;
                    int p=latest[s];
                    if(p<need)continue;
                    int value=dp[p-1]+e-s+1;
                    if(value<=dp[e])continue;
                    auto id=find_if(g.begin(),g.end(),[&](int u){return !used[u];});
                    if(id!=g.end())dp[e]=value,take[e]=*id,at[e]=p;
                }
            }
            if(f[1][e-a].bad&z)lastHarvest=e;
        }
        vector<Slot> plan;
        for(int e=b;e>=a;){
            if(take[e]<0){--e;continue;}
            plan.push_back({take[e],at[e]});e=at[e]-1;
        }
        return {dp[b],move(plan)};
    }
    void apply(int v,const vector<Slot>& plan,int score){
        for(auto x:plan){paint(v,x,1);lanes[v].push_back(x);}
        for(auto x:plan)refresh(x.p,crop[x.id].end);
        gained+=score;
    }
    int screen(int v)const{
        const auto z=boundary::bit(v);
        int n=0;
        for(int d=a;d<=b;++d){
            if((f[0][d-a].live&z)&&(f[1][d-a].live&z))n+=2;
            if((f[0][d-a].bad&z)||(f[1][d-a].bad&z))--n;
        }
        return n;
    }
};

class PhaseAccess {
    const vector<Crop>& crops;
    const vector<vector<int>>& graph;
    int root, n, t;
    vector<vector<unsigned char>> blocked[2], demand[2];
    vector<vector<unsigned char>> unsafe[2], live[2];
    vector<vector<pair<int,vector<int>>>> types;
    vector<vector<Slot>> lanes;
    vector<unsigned char> used;
    vector<int> seen, low;
    int stamp=0;
    void initializeTypeIndex() {
        vector<vector<vector<int>>> groups(t+1,vector<vector<int>>(t+1));
        for(int i=0;i<int(crops.size());++i)groups[crops[i].end][crops[i].start].push_back(i);
        for(int e=1;e<=t;++e)for(int s=1;s<e;++s)if(!groups[e][s].empty())
            types[e].emplace_back(s,move(groups[e][s]));
    }
    int dfs(int v,int parent, const vector<unsigned char>& wall,const vector<unsigned char>& targets,
            vector<unsigned char>& reach,vector<unsigned char>& bad) {
        seen[v]=low[v]=++stamp;reach[v]=1;
        int count=targets[v];bad[v]=targets[v];
        for(int u:graph[v]){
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
    void paint(int v,Slot x,int set) {
        const int end=crops[x.id].end;
        assert(used[x.id]!=set);
        used[x.id]=set;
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
        for(auto a:tasks){lanes[a.cell].push_back({a.crop,a.start});paint(a.cell,{a.crop,a.start},1);}
        for(int d=1;d<=t;++d){phase(0,d);phase(1,d);}
    }

    pair<int,vector<Slot>> proposal(int v) {
        int latest[LAST+1]{}, dp[LAST+1]{}, take[LAST+1], at[LAST+1], occ[LAST+1]{};
        for(auto x:lanes[v])fill(occ+x.p,occ+crops[x.id].end+1,1);
        int firstAllowed=1,lastPlant=0,lastHarvest=0;
        for(int d=1;d<=t;++d){
            // A new crop cannot overlap planting or harvesting on its own cell.
            if(occ[d])firstAllowed=d+1;
            if(!occ[d]&&live[0][d][v])latest[d]=d;
            else latest[d]=latest[d-1];
        }
        firstAllowed=1;
        for(int e=1;e<=t;++e){
            dp[e]=dp[e-1];take[e]=-1;
            if(occ[e])firstAllowed=e+1;
            if(unsafe[0][e][v])lastPlant=e;
            int need=max({firstAllowed,lastPlant,lastHarvest+1});
            if(!occ[e]&&live[1][e][v]&&latest[e-1]>=need){
                for(auto& [s,g]:types[e]){
                    int p=latest[s];
                    if(p<need)continue;
                    int a=dp[p-1]+e-s+1;
                    if(a<=dp[e])continue;
                    auto id=find_if(g.begin(),g.end(),[&](int z){return !used[z];});
                    if(id!=g.end())dp[e]=a,take[e]=*id,at[e]=p;
                }
            }
            if(unsafe[1][e][v])lastHarvest=e;
        }
        vector<Slot> picked;
        for(int e=t;e>=1;){
            if(take[e]<0){--e;continue;}
            picked.push_back({take[e],at[e]});e=at[e]-1;
        }
        return {dp[t],move(picked)};
    }
    void apply(int v,const vector<Slot>& chosen, vector<Task>& answer) {
        for(auto x:chosen){
            paint(v,x,1);lanes[v].push_back(x);answer.push_back({x.id,v,x.p});
        }
        // Same lane's new closed intervals are disjoint.
        for(auto x:chosen)for(int d=x.p;d<=crops[x.id].end;++d){phase(0,d);phase(1,d);}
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
                phase(k,d);
            }
        }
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
    int regionMove(const vector<int>& cells,int a,int b,Rng& rng,LocalMeter& o,
                   Clock::time_point stop,int arms=BOUNDARY_ARMS) {
        ++o.tries;
        const int m=cells.size();
        if(m<2||m>20)return 0;
        LocalCalendar seed(crops,types);
        seed.a=a;seed.b=b;seed.used=used;
        seed.lanes.resize(m);
        vector<int> local(n,-1);
        for(int i=0;i<m;++i)local[cells[i]]=i,seed.lanes[i]=lanes[cells[i]];
        for(int k=0;k<2;++k)seed.f[k].resize(b-a+1);
        if constexpr(BOUNDARY_SHARE){
            seed.f[0][0].init(graph,root,cells,local,blocked[0][a],demand[0][a]);++o.frames;
            int mapped[512];
            for(int d=a;d<=b;++d){
                auto& x=seed.f[1][d-a];
                x.init(graph,root,cells,local,blocked[1][d],demand[1][d],mapped);++o.frames;
                if(d<b){
                    auto& y=seed.f[0][d+1-a];
                    y=x;
                    y.retarget(demand[0][d+1],mapped);
                }
            }
        }else for(int k=0;k<2;++k)for(int d=a;d<=b;++d){
            seed.f[k][d-a].init(graph,root,cells,local,blocked[k][d],demand[k][d]);
            ++o.frames;
        }
        for(int i=0;i<m;++i){
            auto& l=seed.lanes[i];
            for(auto x:l)if(x.p>=a&&crops[x.id].end<=b){
                seed.removed+=crops[x.id].end-crops[x.id].start+1;
                ++seed.deleted;
                seed.paint(i,x,0);
            }
            erase_if(l,[&](auto x){return x.p>=a&&crops[x.id].end<=b;});
        }
        seed.refresh(a,b);
        if(!seed.valid()){++o.unsafe;return 0;}
        vector<uint64_t> jitter(m);
        vector<int> rank(m), oldPosition(m),balance(m);
        iota(rank.begin(),rank.end(),0);
        for(int i=0;i<m;++i){
            jitter[i]=rng.next();
            oldPosition[i]=seed.screen(i);
            balance[i]=0;
            for(auto x:lanes[cells[i]])if(x.p>=a&&crops[x.id].end<=b)
                balance[i]+=crops[x.id].end-crops[x.id].start+1;
        }
        int win=seed.removed;
        vector<vector<Slot>> best;
        for(int mode=0;mode<arms&&Clock::now()<stop;++mode){
            ++o.orders;
            LocalCalendar q=seed;
            sort(rank.begin(),rank.end(),[&](int u,int v){
                if(mode==0)return pair{-oldPosition[u],jitter[u]}<pair{-oldPosition[v],jitter[v]};
                if(mode==1)return pair{oldPosition[u],jitter[u]}<pair{oldPosition[v],jitter[v]};
                return pair{-balance[u],jitter[u]}<pair{-balance[v],jitter[v]};
            });
            for(int i=0;i<m;++i){
                if((i&3)==0&&Clock::now()>=stop)break;
                int z=rank[i];
                if(mode>=3&&i+1<m){
                    // Compare the two most constrained remaining lanes on the same
                    // live exterior. Re-evaluate after each actual placement.
                    int y=rank[i+1];
                    auto [p,ls]=q.propose(z,o);
                    auto [r,rs]=q.propose(y,o);
                    if(r>p){swap(rank[i],rank[i+1]);q.apply(y,rs,r);}
                    else q.apply(z,ls,p);
                }else{
                    auto [value,pick]=q.propose(z,o);
                    if(value)q.apply(z,pick,value);
                }
            }
            if(q.gained>win&&q.valid()){
                win=q.gained;best=move(q.lanes);
            }
        }
        if(best.empty()){++o.rollback;return 0;}
        // Remove all replaced slots before putting the newly assigned identities in place.
        for(int i=0;i<m;++i){
            int v=cells[i];
            for(auto x:lanes[v])if(x.p>=a&&crops[x.id].end<=b)paint(v,x,0);
        }
        for(int i=0;i<m;++i){
            int v=cells[i];
            for(auto x:best[i])if(x.p>=a&&crops[x.id].end<=b)paint(v,x,1);
            lanes[v]=move(best[i]);
        }
        for(int d=a;d<=b;++d){phase(0,d);phase(1,d);}
        ++o.accepted;o.gain+=win-seed.removed;o.cleared+=seed.deleted;
        return win-seed.removed;
    }
    int joint(vector<Task>& answer,const vector<int>& parents,Clock::time_point stop,LocalMeter& o,int fix=0) {
        vector<pair<int,int>> jumps;
        for(int u=0;u<n;++u)if(u!=root)for(int v:graph[u])
            if(v!=root&&u<v&&parents[u]!=v&&parents[v]!=u)jumps.emplace_back(u,v);
        Rng rng; rng.state^=0x52bd6719cb92f33aULL;
        vector<int> seen(n);
        for(int round=1;(fix?round<=fix:Clock::now()<stop);++round){
            vector<int> selected;
            int origin=-1;
            if(!jumps.empty()&&round%4!=0){
                const auto [u,v]=jumps[rng.index(jumps.size())];
                selected={u,v};seen[u]=seen[v]=round;origin=rng.index(2)?v:u;
                ++o.alternates;
            }else{
                origin=rng.index(n);
                if(origin==root)origin=(origin+1)%n;
                selected={origin};seen[origin]=round;
            }
            const int size=std::min(20,9+rng.index(BOUNDARY_SIZE));
            for(int j=0;j<int(selected.size())&&int(selected.size())<size;++j){
                const int u=selected[j];
                const auto& next=graph[u];
                if(next.empty())continue;
                const int pivot=rng.index(next.size());
                for(int i=0;i<int(next.size())&&int(selected.size())<size;++i){
                    int v=next[(pivot+i)%next.size()];
                    if(v!=root&&seen[v]!=round){seen[v]=round;selected.push_back(v);}
                }
            }
            int m=1+rng.index(t);
            if(!lanes[origin].empty()&&round%4==1){
                auto s=lanes[origin][rng.index(lanes[origin].size())];
                m=(s.p+crops[s.id].end)/2;
            }
            const int window=BOUNDARY_WINDOW+rng.index(14),a=max(1,min(t-window+1,m-window/3-rng.index(max(1,window/3))));
            regionMove(selected,a,min(t,a+window-1),rng,o,stop);
        }
        answer=tasks();
        return o.gain;
    }

    pair<int,int> movePlantLater(Clock::time_point stop) {
        int shifted=0, freed=0;
        // A delayed planting deletes walls; added planting demand must itself
        // be immediately reachable on that date, when this cell opens.
        vector<int> cells(n);iota(cells.begin(),cells.end(),0);
        for(int v:cells) {
            if(Clock::now()>=stop)break;
            for(auto& x:lanes[v]) {
                const int p=x.p, latest=crops[x.id].start;
                if(p==latest)continue;
                int q=latest;
                for(;q>p;--q){
                    bool reached=v==root;
                    for(int u:graph[v])reached|=live[0][q][u];
                    if(reached)break;
                }
                if(q==p)continue;
                assert(demand[0][p][v]&&!demand[0][q][v]);
                demand[0][p][v]=0;demand[0][q][v]=1;
                for(int d=p+1;d<=q;++d){
                    assert(blocked[0][d][v]);blocked[0][d][v]=0;
                }
                for(int d=p;d<q;++d){
                    assert(blocked[1][d][v]);blocked[1][d][v]=0;
                }
                x.p=q;
                for(int d=p;d<=q;++d)phase(0,d);
                for(int d=p;d<q;++d)phase(1,d);
                ++shifted;freed+=q-p;
            }
        }
        return {shifted,freed};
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
    pair<int,int> append(vector<Task>& answer, Clock::time_point stop) {
        vector<int> cells(n);iota(cells.begin(),cells.end(),0);
        auto filled=[&](int u){int f=0;for(auto x:lanes[u])f+=crops[x.id].end-x.p+1;return f;};
        sort(cells.begin(),cells.end(),[&](int a,int b){return pair{filled(a),a}<pair{filled(b),b};});
        int attempted=0,gain=0;
        for(int i=0;i<n;){
            if(Clock::now()>=stop)break;
            int best=0,v=-1;vector<Slot> todo;
            for(int j=0;j<8&&i+j<n;++j){
                int c=cells[i+j];
                auto [w,plan]=proposal(c);++attempted;
                if(w>best){best=w;v=c;todo=move(plan);}
            }
            if(v<0){i+=8;continue;}
            apply(v,todo,answer);gain+=best;
            // Reconsider the other lanes in this small group after a placement.
        }
        if constexpr(GRAPH_REPACK){
            int swaps=0,extra=0;
            Rng rng;
            for(int j=0;Clock::now()<stop;++j){
                const int v=j<n?cells[j]:cells[rng.index(n)];
                int inc=repack(v);
                swaps+=inc>0;
                extra+=inc;
            }
            answer=tasks();gain+=extra;
#ifdef AHC023_GATE_DIAGNOSTICS
            std::cerr<<"REPACK "<<extra<<' '<<swaps<<'\n';
#endif
        }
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
        for(int v:mutableCells)if(Clock::now()<treeStop)plan.reopt(v);
    plan.diag.shared=plan.total();
    Rng rng;
    int round=0;
    int proposals=0;
    while(!mutableCells.empty()&&Clock::now()<treeStop) {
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
    plan.diag.raw=plan.total();
#ifdef AHC023_GATE_DIAGNOSTICS
    if constexpr(SLAB_FREQ>0)cerr<<"SLAB "<<plan.slabTried<<' '<<plan.slabAccepted<<' '<<plan.slabGain<<' '<<plan.slabCleared<<'\n';
#endif
    if constexpr(GRAPH_MS>0) {
        PhaseAccess real(t,root,crop,adj,candidate);
        if constexpr(COMPACT_PLANT){
            const auto [n,d]=real.movePlantLater(stop-chrono::milliseconds(15));
            candidate=real.tasks();
#ifdef AHC023_GATE_DIAGNOSTICS
            cerr<<"SHIFT "<<n<<' '<<d<<'\n';
#endif
        }
        auto [gain,tries]=real.append(candidate,stop-chrono::milliseconds(BOUNDARY_MS));
        plan.diag.raw+=gain;
        if constexpr(BOUNDARY_MS>0){
            LocalMeter loops;
            plan.diag.raw+=real.joint(candidate,parent,stop,loops);
#ifdef AHC023_GATE_DIAGNOSTICS
            cerr<<"REGION "<<loops.tries<<' '<<loops.accepted<<' '<<loops.gain<<' '
                <<loops.frames<<' '<<loops.proposals<<' '<<loops.cleared<<' '<<loops.alternates
                <<' '<<loops.unsafe<<' '<<loops.orders<<' '<<loops.rollback<<'\n';
#endif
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
} // namespace gate_lns

#ifndef AHC023_GATE_TEST_ONLY
// Exact cover of each shortest-path layer, allowing a hard node cap with
// still-feasible greedy fallback. Uncovered target predecessor groups form
// connected components; those components have disjoint parent candidates.
static void exactLayerTree(const std::vector<std::vector<int>>& graph,const std::vector<int>& dist,
                          const std::vector<std::vector<int>>& layers,
                          std::vector<int>& parent,std::vector<std::vector<int>>& kids){
    const int n=graph.size();
    std::vector<int> size(n,1),dsu(n),load(n),idx(n,-1);
    std::vector<unsigned char> selected(n);
    int largest=0,cutoff=0,nodes=0;
    auto find=[&](int v){while(dsu[v]!=v){dsu[v]=dsu[dsu[v]];v=dsu[v];}return v;};
    for(int d=int(layers.size())-1;d>0;--d){
        const auto& upper=layers[d-1];
        const auto& targets=layers[d];
        std::vector<std::vector<int>> prev(targets.size());
        for(int i=0;i<int(targets.size());++i){
            int u=targets[i];
            for(int v:graph[u])if(dist[v]==d-1)prev[i].push_back(v);
            assert(!prev[i].empty());
            if(prev[i].size()==1)selected[prev[i].front()]=1;
        }
        for(int u:upper)dsu[u]=u;
        std::vector<int> pending;
        for(int i=0;i<int(targets.size());++i){
            auto& p=prev[i];
            if(std::any_of(p.begin(),p.end(),[&](int u){return selected[u];}))continue;
            pending.push_back(i);
            for(int v:p)dsu[find(v)]=find(p[0]);
        }
        std::vector<std::vector<int>> comp(n);
        for(int i:pending)comp[find(prev[i][0])].push_back(i);
        for(int i=0;i<int(targets.size());++i)
            if(prev[i].size()==1)load[prev[i][0]]+=size[targets[i]];
        for(auto& e:comp)if(!e.empty()){
            std::vector<int> verts;
            for(int i:e)for(int v:prev[i])if(idx[v]<0){idx[v]=verts.size();verts.push_back(v);}
            largest=std::max(largest,int(verts.size()));
            std::vector<unsigned char> covered(e.size());
            std::vector<int> greedy;
            for(int left=e.size();left;){
                int best=-1,cnt=0;
                for(int v:verts){
                    int now=0;for(int j=0;j<int(e.size());++j)
                        now+=!covered[j]&&std::find(prev[e[j]].begin(),prev[e[j]].end(),v)!=prev[e[j]].end();
                    if(now>cnt)best=v,cnt=now;
                }
                assert(best>=0);
                for(int j=0;j<int(e.size());++j)if(!covered[j]&&std::find(prev[e[j]].begin(),prev[e[j]].end(),best)!=prev[e[j]].end())covered[j]=1,--left;
                greedy.push_back(best);
            }
            if(verts.size()<=63&&e.size()<=63){
                using U=unsigned long long;
                std::vector<U> contains(verts.size()),choices(e.size());
                for(int j=0;j<int(e.size());++j)for(int v:prev[e[j]])contains[idx[v]]|=1ULL<<j,choices[j]|=1ULL<<idx[v];
                U bestMask=0;
                for(int v:greedy)bestMask|=1ULL<<idx[v];
                int bestSize=greedy.size();
                auto impact=[&](U mask){
                    int sc[64]{};
                    int sum=0;
                    for(int j=0;j<int(e.size());++j){
                        U q=choices[j]&mask;
                        int use=-1;
                        while(q){int k=std::countr_zero(q);q&=q-1;
                            if(use<0||sc[k]<sc[use])use=k;}
                        assert(use>=0);sc[use]+=size[targets[e[j]]];
                    }
                    for(int q:sc)sum+=q*q;
                    return sum;
                };
                int bestImpact=impact(bestMask),visits=0;
                constexpr int cap=10000;
                auto scan=[&](auto&& self,U left,U used,int count)->void{
                    if(++visits>cap||count>bestSize)return;
                    if(!left){
                        if(count<bestSize)bestSize=count,bestImpact=INT_MAX;
                        if(int z=impact(used);z<bestImpact)bestImpact=z,bestMask=used;
                        return;
                    }
                    if(count==bestSize)return;
                    U q=choices[std::countr_zero(left)];
                    while(q){
                        int k=std::countr_zero(q);q&=q-1;
                        self(self,left&~contains[k],used|(1ULL<<k),count+1);
                        if(visits>cap)return;
                    }
                };
                scan(scan,(1ULL<<e.size())-1,0,0);
                nodes+=visits;cutoff+=visits>cap;
                greedy.clear();
                for(int i=0;i<int(verts.size());++i)if(bestMask>>i&1ULL)greedy.push_back(verts[i]);
            }else ++cutoff;
            for(int u:greedy)selected[u]=1;
            for(int u:verts)idx[u]=-1;
        }
        std::vector<int> inds(targets.size()); std::iota(inds.begin(),inds.end(),0);
        std::sort(inds.begin(),inds.end(),[&](int a,int b){return size[targets[a]]>size[targets[b]];});
        for(int i:inds){
            int u=targets[i],chosen=-1;
            for(int v:prev[i])if(selected[v]&&(chosen<0||load[v]<load[chosen]))chosen=v;
            assert(chosen>=0);
            parent[u]=chosen;kids[chosen].push_back(u);size[chosen]+=size[u];
            if(prev[i].size()>1)load[chosen]+=size[u];
        }
        for(int u:upper)selected[u]=0,load[u]=0;
    }
#ifdef AHC023_GATE_DIAGNOSTICS
    std::cerr<<"LAYERCOVER "<<largest<<' '<<nodes<<' '<<cutoff<<'\n';
#endif
}

int main() {
    std::ios::sync_with_stdio(false); std::cin.tie(nullptr);
    const auto stop=gate_lns::Clock::now()+std::chrono::milliseconds(AHC023_BUDGET);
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
    exactLayerTree(adj,dist,layers,parent,children);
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
    std::cout<<result.size()<<'\n';
    for(auto [crop,cell,start]:result)
        std::cout<<crop+1<<' '<<cell/w<<' '<<cell%w<<' '<<start<<'\n';
}
#endif
