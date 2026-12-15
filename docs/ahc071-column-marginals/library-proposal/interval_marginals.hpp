#pragma once
#include <algorithm>
#include <cassert>
#include <vector>

/*
Proposal: minimum costs of a left-to-right path with each position
required covered or not covered. An arc covers all positions [from,to),
or none. Arc presence itself defines whether the path is legal.
Use an infinite sentinel with headroom for any finite path sum.
*/
template <class Cost>
struct IntervalDagMarginals {
  struct Arc { int to; Cost cost; bool covers; };
  struct Result { Cost best; std::vector<Cost> covered,uncovered,permit_skip; };

  explicit IntervalDagMarginals(int size,Cost infinite)
      : width(size), inf(infinite), graph(size) { assert(width>=0); }

  void add(int from,int to,Cost value,bool covers=true){
    assert(0<=from&&from<to&&to<=width);
    graph[from].push_back({to,value,covers});
  }

  Result run() const {
    std::vector<Cost> prefix(width+1,inf),suffix(width+1,inf);
    prefix[0]=suffix[width]=Cost{};
    for(int p=0;p<width;++p)if(prefix[p]!=inf)
      for(const auto& a:graph[p])
        prefix[a.to]=std::min(prefix[a.to],prefix[p]+a.cost);
    for(int p=width-1;p>=0;--p)
      for(const auto& a:graph[p])if(suffix[a.to]!=inf)
        suffix[p]=std::min(suffix[p],a.cost+suffix[a.to]);

    Result out{suffix[0],std::vector<Cost>(width,inf),
       std::vector<Cost>(width,inf),std::vector<Cost>(width,inf)};
    for(int p=0;p<width;++p)if(prefix[p]!=inf){
      // Best cost when a zero-cost one-position skip is added at p.
      if(suffix[p+1]!=inf)out.permit_skip[p]=std::min(out.best,prefix[p]+suffix[p+1]);
      else out.permit_skip[p]=out.best;
      for(const auto& a:graph[p])if(suffix[a.to]!=inf){
        const Cost trial=prefix[p]+a.cost+suffix[a.to];
        auto& dst=a.covers?out.covered:out.uncovered;
        for(int x=p;x<a.to;++x)dst[x]=std::min(dst[x],trial);
      }
    }else out.permit_skip[p]=out.best;
    return out;
  }
private:
  int width;
  Cost inf;
  std::vector<std::vector<Arc>> graph;
};

