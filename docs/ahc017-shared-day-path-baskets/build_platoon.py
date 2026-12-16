#!/usr/bin/env python3
"""Larger structured ruin/rebuild repair, independently of 3–4 item exact DP."""
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'engine-share-bounds.cpp').read_text()
a='namespace floor17 {\nstruct Floor'
assert s.count(a)==1
s=s.replace(a,(p/'wide_block.inc').read_text()+'\n'+a)
a='    share17::Live shared(sites.count);'
assert s.count(a)==1
s=s.replace(a,a+'\n    platoon17::Live platoon(sites.count);')
a='''        ++stats.checked;price.guided+=guided;
        if constexpr(AHC017_SHARE)'''
assert s.count(a)==1
s=s.replace(a,'''        ++stats.checked;price.guided+=guided;
        if constexpr(AHC017_PLATOON)if(rotated&&stats.proposals%AHC017_PLATOON_RATE==0&&
            (AHC017_FIXED_PROPOSALS||SearchClock::now()+std::chrono::milliseconds(20)<stop)){
            if(platoon.attempt(r,g,sites,cache,sys,guide,x,load,index,timestamp,p,stop,stats,cost,best))continue;
        }
        if constexpr(AHC017_SHARE)''')
a='    const auto& sh=share17::profile;'
assert s.count(a)==1
s=s.replace(a,'''    const auto& pl=platoon17::met;
    std::cerr<<"platoon_offer="<<pl.offered<<" platoon_tried="<<pl.tried<<" platoon_accept="<<pl.committed
             <<" platoon_moved="<<pl.changed<<" platoon_abort="<<pl.abort<<" platoon_tie="<<pl.no_improvement
             <<" platoon_infeasible="<<pl.bad<<" platoon_open="<<pl.update<<" platoon_cut="<<pl.connections
             <<" platoon_trials="<<pl.greedy<<" platoon_cluster="<<pl.rerouted<<" platoon_gain="<<pl.gain<<' ';
'''+a)
(p/'engine-platoon.cpp').write_text(s)
