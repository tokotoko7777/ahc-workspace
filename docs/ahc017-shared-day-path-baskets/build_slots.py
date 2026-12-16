#!/usr/bin/env python3
"""Exact fixed-capacity four-day reassignment with two repair slots on one or two days."""
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'engine-share-cutoff.cpp').read_text()
a='namespace floor17 {\nstruct Floor'
assert s.count(a)==1
s=s.replace(a,(p/'slots17.inc').read_text()+'\n'+a)
a='    share17::Live shared(sites.count);'
assert s.count(a)==1
s=s.replace(a,a+'\n    slots17::Live slots(sites.count);')
a='''        ++stats.checked;price.guided+=guided;
        if constexpr(AHC017_SHARE)'''
assert s.count(a)==1
s=s.replace(a,'''        ++stats.checked;price.guided+=guided;
        if constexpr(AHC017_SLOTS)if(rotated&&stats.proposals%AHC017_SLOTS_RATE==0&&
            (AHC017_FIXED_PROPOSALS||SearchClock::now()+std::chrono::milliseconds(12)<stop)){
            if(slots.propose(r,g,sites,cache,sys,guide,x,index,timestamp,p,stop,stats,cost,best))continue;
        }
        if constexpr(AHC017_SHARE)''')
a='    const auto& sh=share17::profile;'
assert s.count(a)==1
s=s.replace(a,'''    const auto& sw=slots17::stat;
    std::cerr<<"slot_trigger="<<sw.trigger<<" slot_offered="<<sw.proposed<<" slot_move="<<sw.total
             <<" slot_proof="<<sw.full<<" slot_abort="<<sw.abort<<" slot_cap="<<sw.cap<<" slot_edges="<<sw.reroute
             <<" slot_same="<<sw.same<<" slot_three="<<sw.three<<" slot_four="<<sw.four
             <<" slot_exact="<<sw.exact<<" slot_roots="<<sw.roots<<" slot_cut="<<sw.cut<<" slot_loop="<<sw.loop
             <<" slot_relaxed="<<sw.relaxed<<" slot_gain="<<sw.gain<<' ';
'''+a)
(p/'engine-slots.cpp').write_text(s)
