#pragma GCC optimize("O3")
#include "library/masked-bfs-workspace.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <ctime>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

using Graph = std::vector<std::vector<int>>;
struct Query { int slot, root, graph; std::string allow; };
using Digest = std::uint64_t;
constexpr Digest basis = 14695981039346656037ull;
constexpr void mix(Digest& h, std::uint32_t v){h=(h^v)*1099511628211ull;}
void require(bool v,const char* reason){if(!v)throw std::runtime_error(reason);}

struct Plain {
  std::vector<int> d,p,q;
  std::vector<unsigned char> seen;
  Plain(int n,bool paths):d(paths?n:0,-1),p(paths?n:0),q(n),seen(paths?0:n) {}
  int distance(int v)const{return d[v];}
  int parent(int v)const{return d[v]<0?-1:p[v];}
  template<bool Paths> bool reached(int v)const{
    if constexpr(Paths)return d[v]>=0;else return seen[v]!=0;
  }
  template<bool Paths,bool Reset,class Allow>
  void search(const Graph& g,int root,const Allow& allow){
    if constexpr(Reset){
      if constexpr(Paths)std::fill_n(d.begin(),g.size(),-1);
      else std::fill_n(seen.begin(),g.size(),0);
    }
    if(!allow(root))return;
    q[0]=root;
    if constexpr(Paths)d[root]=0,p[root]=root;else seen[root]=1;
    int tail=1;
    for(int head=0;head<tail;++head){
      int v=q[head];
      for(int u:g[v]){
        if(reached<Paths>(u)||!allow(u))continue;
        if constexpr(Paths)d[u]=d[v]+1,p[u]=v;else seen[u]=1;
        q[tail++]=u;
      }
    }
  }
};

struct Stamp:MaskedBfsWorkspace {
  using MaskedBfsWorkspace::MaskedBfsWorkspace;
  template<bool Paths> bool reached(int v)const{return reachable(v);}
  template<bool Paths,class Allow>
  void search(const Graph& g,int root,const Allow& allow){
    if constexpr(Paths)run(g,root,allow);else flood(g,root,allow);
  }
};

struct Data {
  std::vector<Query> queries;
  std::vector<Graph> graphs;
  int capacity=0;
  bool paths=false;
};

Data read_tape(){
  Data a;char kind;
  for(Query q;std::cin>>kind>>q.slot;){
    int n;require(bool(std::cin>>n>>q.root>>q.allow),"query header");
    require(kind=='D'||kind=='R',"kind");
    if(a.queries.empty())a.paths=(kind=='D');
    require(a.paths==(kind=='D')&&0<=q.slot&&q.slot<5&&0<=q.root&&q.root<n&&
      int(q.allow.size())==n&&q.allow.find_first_not_of("01")==std::string::npos,"query");
    Graph g(n);
    for(auto& row:g){
      int count;require(bool(std::cin>>count)&&count>=0,"edge count");row.resize(count);
      for(int& u:row)require(bool(std::cin>>u)&&0<=u&&u<n,"edge");
    }
    // Real calls reuse ordered adjacency for each graph; do not time accidental
    // copies created by the text logging format.
    auto i=std::find(a.graphs.begin(),a.graphs.end(),g);
    q.graph=i-a.graphs.begin();
    if(i==a.graphs.end())a.graphs.emplace_back(std::move(g));
    a.queries.emplace_back(std::move(q));a.capacity=std::max(a.capacity,n);
  }
  require(a.queries.size()==128&&std::cin.eof(),"expected 128 tape entries");return a;
}

using Counts=std::array<std::uint64_t,3>; // n labels, visited labels, edges scanned
template<bool Paths> auto validate(const Data& a, std::vector<Plain>& fill,std::vector<Stamp>& stamp){
  Digest h=basis;Counts c{};
  for(const Query& q:a.queries){
    const auto& g=a.graphs[q.graph];
    auto allow=[&](int v){return q.allow[v]=='1';};
    Plain f(g.size(),Paths);
    auto& p=fill[q.slot];auto& s=stamp[q.slot];
    f.search<Paths,false>(g,q.root,allow);
    p.search<Paths,true>(g,q.root,allow);
    s.search<Paths>(g,q.root,allow);
    for(int v=0;v<int(g.size());++v){
      const bool r=f.reached<Paths>(v);
      require(r==p.template reached<Paths>(v)&&r==s.template reached<Paths>(v),"reach mismatch");
      ++c[0];if(r){++c[1];c[2]+=g[v].size();}
      mix(h,r);
      if constexpr(Paths){
        require(f.distance(v)==p.distance(v)&&f.distance(v)==s.distance(v),"dist mismatch");
        require(f.parent(v)==p.parent(v)&&f.parent(v)==s.parent(v),"parent mismatch");
        mix(h,s.distance(v));mix(h,s.parent(v));
      }
    }
  }
  return std::pair{h,c};
}

struct Output {
  std::vector<int> d,p;
  std::vector<unsigned char> reachable;
  explicit Output(int n):d(n),p(n),reachable(n){}
  template<bool Paths,bool Copy,class Arm>
  void read(const Arm& a,const Query& q,const Graph& g,Digest& h){
    int n=g.size();
    // Deterministic, explicit consumer (not an exact call trace).
    // Real solver-path equivalence was checked separately.
    int probe=(q.root+n/2)%n;
    if constexpr(Copy){
      if constexpr(Paths){
        for(int v=0;v<n;++v)d[v]=a.distance(v),p[v]=a.parent(v);
        asm volatile(""::"g"(d.data()),"g"(p.data()):"memory");
        mix(h,d[q.root]);mix(h,d[probe]);mix(h,p[probe]);
      }else{
        for(int v=0;v<n;++v)reachable[v]=a.template reached<Paths>(v);
        asm volatile(""::"g"(reachable.data()):"memory");
        mix(h,reachable[q.root]);mix(h,reachable[probe]);
      }
    }else{
      if constexpr(Paths){mix(h,a.distance(q.root));mix(h,a.distance(probe));mix(h,a.parent(probe));}
      else{mix(h,a.template reached<Paths>(q.root));mix(h,a.template reached<Paths>(probe));}
    }
  }
};
using Clock=std::chrono::steady_clock;
struct Result {Digest hash;long long wall_ns,cpu_ns;};
template<int Arm,bool Paths,bool Copy>
Result timed(const Data& a,int reps,std::vector<Plain>& fill,std::vector<Stamp>& stamp,Output& out){
  Digest h=basis;
  auto start_cpu=std::clock();auto start=Clock::now();
  for(int i=0;i<reps;++i)for(const Query& q:a.queries){
    const auto& g=a.graphs[q.graph];
    auto allow=[&](int v){return q.allow[v]=='1';};
    if constexpr(Arm==0){
      // Size matches the active graph, including init and per-call frees.
      Plain f(g.size(),Paths);f.search<Paths,false>(g,q.root,allow);out.read<Paths,Copy>(f,q,g,h);
    }else if constexpr(Arm==1){
      auto& f=fill[q.slot];f.search<Paths,true>(g,q.root,allow);out.read<Paths,Copy>(f,q,g,h);
    }else{
      auto& s=stamp[q.slot];s.search<Paths>(g,q.root,allow);out.read<Paths,Copy>(s,q,g,h);
    }
  }
  const auto wall=std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now()-start).count();
  auto ticks=std::clock()-start_cpu;
  return {h,wall,static_cast<long long>(1000000000.0*ticks/CLOCKS_PER_SEC)};
}

template<bool Paths> void run(const Data& a,int reps){
  std::vector<Plain> fill;std::vector<Stamp> stamp;
  fill.reserve(5);stamp.reserve(5);
  for(int j=0;j<5;++j)fill.emplace_back(a.capacity,Paths),stamp.emplace_back(a.capacity);
  Output out(a.capacity);
  auto [digest,count]=validate<Paths>(a,fill,stamp);
  std::cout<<"# "<<(Paths?'D':'R')<<' '<<a.queries.size()<<' '<<a.graphs.size()<<' '
    <<a.capacity<<' '<<count[0]<<' '<<count[1]<<' '<<count[2]<<' '<<digest<<'\n';
  auto choose=[&](int j,bool copy,int n){
    if(copy){
      if(j==0)return timed<0,Paths,true>(a,n,fill,stamp,out);
      if(j==1)return timed<1,Paths,true>(a,n,fill,stamp,out);
      return timed<2,Paths,true>(a,n,fill,stamp,out);
    }
    if(j==0)return timed<0,Paths,false>(a,n,fill,stamp,out);
    if(j==1)return timed<1,Paths,false>(a,n,fill,stamp,out);
    return timed<2,Paths,false>(a,n,fill,stamp,out);
  };
  for(bool copy:{false,true})for(int j=0;j<3;++j)choose(j,copy,2);
  std::cout<<"round,position,consumer,arm,reps,wall_ns,cpu_ns,hash\n";
  std::array<int,3> perm={0,1,2};Digest expect=0;
  for(int round=0;round<6;++round){
    for(int k=0;k<2;++k){
      bool copy=(k+round)%2;
      for(int p=0;p<3;++p){
        int j=perm[p];auto r=choose(j,copy,reps);
        if(round==0&&p==0&&k==0)expect=r.hash;
        require(r.hash==expect,"consumer mismatch");
        constexpr const char* arms[]={"fresh","reset","stamp"};
        std::cout<<round<<','<<p<<','<<(copy?"copy":"probe")<<','<<arms[j]<<','<<reps<<','
          <<r.wall_ns<<','<<r.cpu_ns<<','<<r.hash<<'\n';
      }
    }
    std::next_permutation(perm.begin(),perm.end());
  }
}
int main(int argc,char** argv){
  std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
  require(argc==2,"usage: tape_speed REPETITIONS < TAPE");
  int reps=std::stoi(argv[1]);require(0<reps&&reps<=8192,"repetitions");
  Data a=read_tape();
  if(a.paths)run<true>(a,reps);else run<false>(a,reps);
}
