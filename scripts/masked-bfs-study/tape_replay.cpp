#pragma GCC optimize("O3")
#include "library/masked-bfs-workspace.hpp"
#include <array>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

struct Query {
  char kind;
  int slot, root;
  std::string allow;
  std::vector<std::vector<int>> graph;
};
struct Filled {
  std::vector<int> dist,parent,queue;
  std::vector<std::uint8_t> seen;
  explicit Filled(int n) : dist(n),parent(n),queue(n),seen(n) {}

  int parent_of(int v) const { return dist[v]<0 ? -1 : parent[v]; }

  template<bool Paths>
  void run(const Query& q) {
    const int n=q.graph.size();
    if constexpr (Paths) {
      std::fill_n(dist.begin(),n,-1);
    } else std::fill_n(seen.begin(),n,0);
    if (q.allow[q.root]=='0') return;
    int head=0,end=0;queue[end++]=q.root;
    if constexpr (Paths) dist[q.root]=0,parent[q.root]=q.root;
    else seen[q.root]=1;
    for (;head<end;++head) {
      int v=queue[head];
      for(int u:q.graph[v]){
        const bool visited=Paths ? dist[u]>=0 : seen[u];
        if(visited||q.allow[u]=='0')continue;
        if constexpr (Paths) dist[u]=dist[v]+1,parent[u]=v;
        else seen[u]=1;
        queue[end++]=u;
      }
    }
  }
};
struct Work {
  std::uint64_t nodes=0,edges=0,result=14695981039346656037ull;
  void mix(std::uint32_t value){result=(result^value)*1099511628211ull;}
};
int main(int argc,char** argv){
  std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
  const std::string arm=argc>1?argv[1]:"check";
  const int reps=argc>2?std::stoi(argv[2]):1;
  assert(arm=="check"||arm=="fill"||arm=="stamp");assert(reps>0);
  std::vector<Query> a;
  int maxn=0;
  for(Query q;std::cin>>q.kind>>q.slot;){
    int n;std::cin>>n>>q.root>>q.allow;
    assert(0<=q.slot&&q.slot<5&&0<=q.root&&q.root<n&&int(q.allow.size())==n);
    assert(q.kind=='D'||q.kind=='R');
    q.graph.resize(n);
    for(auto& row:q.graph){
      int sz;std::cin>>sz;row.resize(sz);
      for(int& u:row){std::cin>>u;assert(0<=u&&u<n);}
    }
    maxn=std::max(maxn,n);a.emplace_back(std::move(q));
  }
  assert(!a.empty());
  std::array<Filled,5> fill{Filled(maxn),Filled(maxn),Filled(maxn),Filled(maxn),Filled(maxn)};
  std::array<MaskedBfsWorkspace,5> stamp{MaskedBfsWorkspace(maxn),MaskedBfsWorkspace(maxn),
      MaskedBfsWorkspace(maxn),MaskedBfsWorkspace(maxn),MaskedBfsWorkspace(maxn)};
  Work w;
  for(int r=0;r<reps;++r)for(const auto& q:a){
    auto& f=fill[q.slot];
    auto& s=stamp[q.slot];
    const bool paths=q.kind=='D';
    auto allow=[&](int v){return q.allow[v]=='1';};
    if(arm!="fill"){
      if(paths)s.run(q.graph,q.root,allow);else s.flood(q.graph,q.root,allow);
    }
    if(arm!="stamp"){
      if(paths)f.run<true>(q);else f.run<false>(q);
    }
    if(arm=="check"){
      for(int v=0;v<static_cast<int>(q.graph.size());++v){
        bool reached=paths?f.dist[v]>=0:f.seen[v];
        assert(s.reachable(v)==reached);
        if(paths){assert(s.distance(v)==f.dist[v]);assert(s.parent(v)==f.parent_of(v));}
        w.mix(reached);
        if(paths){w.mix(s.distance(v));w.mix(s.parent(v));}
        if(reached){++w.nodes;w.edges+=q.graph[v].size();}
      }
    }else{
      // Identical fixed result queries in timing arms, separate from exact
      // exhaustive result checking. No full-board hashing in the hot loop.
      const int vp=(q.root+int(q.graph.size())/2)%q.graph.size();
      if(arm=="fill"){
        if(paths){w.mix(f.dist[vp]);w.mix(f.parent_of(vp));}
        else w.mix(f.seen[vp]);
      }else{
        if(paths){w.mix(s.distance(vp));w.mix(s.parent(vp));}
        else w.mix(s.reachable(vp));
      }
    }
  }
  std::cout<<"queries="<<a.size()<<" repetitions="<<reps<<" reached="<<w.nodes
    <<" adjacency_scans="<<w.edges<<" result="<<w.result<<'\n';
}
