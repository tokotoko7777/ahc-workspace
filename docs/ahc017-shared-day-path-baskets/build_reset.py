#!/usr/bin/env python3
"""Rebuild all closures in two worker days together from the shared unrestricted graph."""
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'engine-share-witness.cpp').read_text()
a='namespace floor17 {\nstruct Floor'
assert s.count(a)==1
s=s.replace(a,(p/'day_reset.inc').read_text()+'\n'+a)
a='    share17::Live shared(sites.count);'
assert s.count(a)==1
s=s.replace(a,a+'\n    reset17::Reset reset(sites.count);')
a='''        ++stats.checked;price.guided+=guided;
        if constexpr(AHC017_SHARE)'''
assert s.count(a)==1
s=s.replace(a,'''        ++stats.checked;price.guided+=guided;
        if constexpr(AHC017_PAIR_RESET)if(rotated&&stats.proposals%AHC017_PAIR_RESET_RATE==0&&
          (AHC017_FIXED_PROPOSALS||SearchClock::now()+std::chrono::milliseconds(55)<stop)){
            if(reset.try_for(r,g,sites,cache,sys,guide,x,load,index,timestamp,p,stop,stats,cost,best))continue;
        }
        if constexpr(AHC017_SHARE)''')
a='    const auto& sh=share17::profile;'
assert s.count(a)==1
s=s.replace(a,'''    const auto& rs=reset17::profile;
    std::cerr<<"reset_try="<<rs.attempt<<" reset_legal="<<rs.legal<<" reset_win="<<rs.wins<<" reset_edges="<<rs.moved
             <<" reset_stuck="<<rs.unplaced<<" reset_time="<<rs.expired<<" reset_stop="<<rs.root_stop
             <<" reset_branches="<<rs.branch<<" reset_cut="<<rs.cuts<<" reset_grow="<<rs.growth
             <<" reset_base="<<rs.base_build<<" reset_gain="<<rs.gain<<' ';
'''+a)
(p/'engine-reset.cpp').write_text(s)
