#!/usr/bin/env python3
"""Same monotone constructor: skip all root patches when existing exact trees survive."""
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'engine-deep-warm.cpp').read_text()
def put(a,b):
 global s
 assert s.count(a)==1,(s.count(a),a)
 s=s.replace(a,b)
put('namespace monotone17 {\nstruct Stats','''#ifndef AHC017_WARM_ZEROFAST
#define AHC017_WARM_ZEROFAST 0
#endif
namespace zerowarm17 { int avoided=0,checks=0; }
namespace monotone17 {
struct Stats''')
put('''    std::vector<int> colors(r.m,-1),loads(r.d,0),order(r.m),day_order(r.d);''','''    const bool weights_positive=std::all_of(weight.begin(),weight.end(),[](int w){return w>0;});
    std::vector<int> colors(r.m,-1),loads(r.d,0),order(r.m),day_order(r.d);''')
put('''        const int count=choose(e);
        int bestday=-1;I64 bestloss=std::numeric_limits<I64>::max();''','''        const int count=choose(e);
        if constexpr(AHC017_WARM_ZEROFAST)if(count&&weights_positive&&risk[day_order[0]]==0){
            // A zero price here is zero supported children, not just a zero
            // heuristic integer: every used parent contributes positive
            // weight times a nonempty subtree. All exact trees survive, so
            // distances and legal connectivity are unchanged on this day.
            if(SearchClock::now()>=until)return {};
            const int d=day_order[0];
            colors[e]=d;
            if constexpr(AHC017_WARM_ZEROFAST>=2){
                for(int i=0;i<nr;++i){
                    const auto& old=table[d*nr+i];::Patch z;
                    sparse17::ledger(work,old,d,-1,e,z,updates);
                    assert(z.connected&&!z.changed&&z.sum==old.sum);++zerowarm17::checks;
                }
            }
            ++stat.choices;++stat.placed;++loads[d];zerowarm17::avoided+=nr;
            continue;
        }
        int bestday=-1;I64 bestloss=std::numeric_limits<I64>::max();''')
put('''    const auto& shs=scaffold17::st;''','''    std::cerr<<"monotone_zero_roots="<<zerowarm17::avoided<<" monotone_zero_verified="<<zerowarm17::checks<<' ';
    const auto& shs=scaffold17::st;''')
(p/'engine-zero-warm.cpp').write_text(s)
