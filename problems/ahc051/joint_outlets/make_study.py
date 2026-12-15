#!/usr/bin/env python3
"""Expand the new exact neighborhood into the own frozen graft source."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parent
cpp=(root/"incumbent.cpp").read_text()
header=(root/"joint_outlets.hpp").read_text().replace("#pragma once\n","")
def replace(a,b):
    global cpp
    assert cpp.count(a)==1,(a,cpp.count(a))
    cpp=cpp.replace(a,b)
replace("    const auto cutoff=min(limit,Clock::now()+2*extra);",
        "    const auto cutoff=limit; // fixed warm work: all original five trees and up to four grafts")
replace("struct Problem{",header+"""
#ifndef AHC051_OUTLETS_ARM
#define AHC051_OUTLETS_ARM 2
#endif
#ifndef AHC051_BUDGET_MS
#define AHC051_BUDGET_MS 1380
#endif
struct Problem{""")
# Keep genuine old topological/geometry scan order for wholly reachable starts.
replace("    for(int v:top)if(v>=n){edges.push_back({v,g[v].a});edges.push_back({v,g[v].b});}",
"""    vector<char> listed(in);
    for(int v:top)if(v>=n){edges.push_back({v,g[v].a});edges.push_back({v,g[v].b}); listed[v]=1;}
    // A bypass doesn't uninstall hardware; old disconnected belts also block future grafts.
    for(int v=n;v<in;++v)if(g[v].k>=0&&!listed[v]){
      edges.push_back({v,g[v].a});edges.push_back({v,g[v].b});
    }""")
methods=r'''
  bool rewire_sweep(Clock::time_point limit,outlets::Meter& met) {
    ++met.sweeps;
    auto d=std::make_unique<outlets::Context<Problem>>(*this);
    vector<int> shortlist;
    vector<double> total(in);
    for(int u:d->order)if(u>=n&&d->reachable[u]){
      double s=0.;
      for(int c=0;c<n;++c)s+=d->flow[u][c];
      if(s>outlets::eps){total[u]=s;shortlist.push_back(u);}
    }
    std::sort(shortlist.begin(),shortlist.end(),[&](int a,int b){
      return total[a]!=total[b]?total[a]>total[b]:a<b;
    });
    bool changed=false;
    for(int u:shortlist) {
      if(Clock::now()>=limit)break;
      if(!d->reachable[u])continue;
      const auto edit=d->choose_for(u,met);
      if(edit.gain<=outlets::eps)continue;
      const Node prior=g[u];
      const bool topology=std::minmax(prior.a,prior.b)!=std::minmax(edit.node.a,edit.node.b);
      const auto oldValue=d->whole();
      g[u]=edit.node;
      auto next=std::make_unique<outlets::Context<Problem>>(*this);
      const double realGain=next->whole()-oldValue;
      assert(std::abs(realGain-edit.gain)<1e-9);
      if(realGain<=outlets::eps){g[u]=prior;continue;}
      if(topology) {
        ++met.topology;
        met.both+=(edit.node.a!=prior.a&&edit.node.b!=prior.b);
        met.earlier+=(d->rank[edit.node.a]<d->rank[u]||d->rank[edit.node.b]<d->rank[u]);
        met.revived+=(!d->reachable[edit.node.a]||!d->reachable[edit.node.b]);
        met.same+=(edit.node.a==edit.node.b);
      }
      for(int v=n;v<in;++v)met.bypass+=(d->reachable[v]&&!next->reachable[v]);
      ++met.changed;
      met.gain+=realGain;
      changed=true;
      d=std::move(next);
      reorder();
    }
    return changed;
  }
  uint64_t signature(const vector<Node>& gg,const vector<int>& assignment,int r) const {
    uint64_t h=0xcbf29ce484222325ULL;
    auto put=[&](int u){h=(h^uint64_t(u+2))*0x100000001b3ULL;};
    put(r);
    for(int u:assignment)put(u);
    for(int i=n;i<in;++i){put(gg[i].a);put(gg[i].b);put(gg[i].k);}
    return h;
  }
'''
replace("  void run(Clock::time_point limit){",methods+"  void run(Clock::time_point limit){")
extend=r'''
    const double warm=best;
    const auto warmSignature=signature(best_g,best_id,best_root);
    outlets::Meter met;
    if(AHC051_OUTLETS_ARM!=0){
      g=best_g;root=best_root;id=best_id;reorder();
      if(AHC051_OUTLETS_ARM==3) {
        // Deliberately keep all installed sites, intake and processor assignment fixed.
        for(int i=0;i<8&&Clock::now()<limit;++i)if(!rewire_sweep(limit,met))break;
        const outlets::Context<Problem> s(*this);
        keep(s.whole());
      } else {
        for(int attempt=0;attempt<128&&Clock::now()<limit;++attempt) {
          ++met.trials;
          if(attempt>0) {
            ++met.restarts;
            shuffle(order.begin(),order.end(),rng);
            build(order);init();keep(match());fit_tree(limit,keep);
          }
          for(int phase=0;phase<64&&Clock::now()<limit;++phase) {
            if(AHC051_OUTLETS_ARM==2&&(phase%2==0)&&rewire_sweep(limit,met)) {
              // Rewire decisions are based on *fixed* assignment. Matching and
              // old refits are only done subsequently, as further legal moves.
              keep(match());
              fit_tree(limit,keep);
            }
            if(Clock::now()>=limit||!graft(limit))break;
            ++met.grafts;
            keep(match());
            fit_tree(limit,keep);
          }
        }
      }
    }
#ifdef AHC051_OUTLETS_DIAG
    std::cerr<<"Outlets "<<std::llround(1e9*(1-warm/n))<<" "<<warmSignature
             <<" "<<met.trials<<" "<<met.sweeps<<" "<<met.sites<<" "<<met.legal
             <<" "<<met.blocked<<" "<<met.ancestor<<" "<<met.dots
             <<" "<<met.changed<<" "<<met.topology<<" "<<met.both<<" "<<met.earlier
             <<" "<<met.revived<<" "<<met.bypass<<" "<<met.same<<" "<<met.grafts
             <<" "<<met.restarts<<" "<<met.gain<<"\n";
#endif
'''
replace('    cerr<<"base="',extend+'    cerr<<"base="')
replace("int main(){\n  const auto limit=Clock::now()+chrono::milliseconds(1400);",
"""#ifndef AHC051_OUTLETS_LIBRARY_ONLY
int main(){
  const auto limit=Clock::now()+chrono::milliseconds(AHC051_BUDGET_MS);""")
cpp+="\n#endif\n"
Path(sys.argv[1]).write_text(cpp)
