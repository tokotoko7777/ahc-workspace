#!/usr/bin/env python3
"""Independent priority parent: exact clean-graph cost of closing a road, not the local proxy."""
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'engine-deep-warm.cpp').read_text()
def put(a,b):
 global s
 assert s.count(a)==1,(s.count(a),a)
 s=s.replace(a,b)
put('namespace monotone17 {\nstruct Stats','''#ifndef AHC017_COUNTERFACTUAL
#define AHC017_COUNTERFACTUAL 0
#endif
namespace counter17 {
struct Count{int measured=0,roots=0,vary=0,bad=0,deadline=0,whole=0;} st;
}
namespace monotone17 {
struct Stats''')
put('''    if constexpr(AHC017_WARM_RESTARTS)if(attempt){''','''    if constexpr(AHC017_COUNTERFACTUAL){
        // The existing heavy-first priority estimates the damage from a
        // single child ingress and its old subtree. Exact closure evaluates
        // which descendants really need those detours in the clean graph.
        const auto now=SearchClock::now();
        const auto end=std::min(now+std::chrono::milliseconds(AHC017_COUNTERFACTUAL==1?410:175),
           until-std::chrono::milliseconds(200));
        const int limit=AHC017_COUNTERFACTUAL==1?r.m:std::min(r.m,r.n/2);
        int measured_here=0;
        UpdateStats work_done;
        ::Patch patch;
        for(int j=0;j<limit;++j){
            if(SearchClock::now()>=end){++counter17::st.deadline;break;}
            const int e=order[j];
            colors[e]=0;
            I64 total=0;bool possible=true;
            for(int k=0;k<nr;++k){
                const auto& t=table[k];const auto edge=g.e[e];
                if(t.parent[edge.a]!=e&&t.parent[edge.b]!=e)continue;
                sparse17::ledger(work,t,0,-1,e,patch,work_done);
                ++counter17::st.roots;
                if(!patch.connected){possible=false;break;}
                total+=I64(weight[k])*(patch.sum-t.sum);
            }
            colors[e]=-1;
            const I64 value=possible?total:(I64(1)<<54);
            if(value!=priority[e])++counter17::st.vary;
            priority[e]=value;
            counter17::st.bad+=!possible;
            ++counter17::st.measured;++measured_here;
        }
        counter17::st.whole+=measured_here==r.m;
        std::sort(order.begin(),order.end(),[&](int a,int b){return std::pair(priority[a],a)>std::pair(priority[b],b);});
    }
    if constexpr(AHC017_WARM_RESTARTS)if(attempt){''')
put('''    const auto& shs=scaffold17::st;''','''    const auto& cf=counter17::st;
    std::cerr<<"counterfactual_edges="<<cf.measured<<" counterfactual_roots="<<cf.roots
             <<" counterfactual_changed="<<cf.vary<<" counterfactual_bad="<<cf.bad
             <<" counterfactual_deadline="<<cf.deadline<<" counterfactual_complete="<<cf.whole<<' ';
    const auto& shs=scaffold17::st;''')
(p/'engine-counterfactual.cpp').write_text(s)
