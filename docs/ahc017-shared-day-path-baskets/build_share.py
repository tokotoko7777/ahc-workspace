#!/usr/bin/env python3
"""Insert exact day-mask trials into the proven frozen 14eq search. No baseline edit."""
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'frozen14.cpp').read_text()
a='namespace floor17 {\nstruct Floor'
assert s.count(a)==1
s=s.replace(a,(p/'share17.inc').read_text()+'\n'+(p/'share_live.inc').read_text()+'\n'+a)
a0=s.index(a);a1=s.index('#ifndef AHC017_MONOTONE',a0)
t=s[a0:a1]
a='    SearchRng destinations{0xa7a9023cdf52c991uLL};'
assert t.count(a)==1
t=t.replace(a,a+'\n    share17::Live shared(sites.count);')
a='''        ++stats.checked;price.guided+=guided;
        if constexpr(AHC017_DESTS)'''
assert t.count(a)==1
t=t.replace(a,'''        ++stats.checked;price.guided+=guided;
        if constexpr(AHC017_SHARE)if(stats.proposals%AHC017_SHARE_RATE==0&&
            (AHC017_FIXED_PROPOSALS||SearchClock::now()+std::chrono::milliseconds(6)<stop)){
            if(shared.attempt(r,g,sites,cache,sys,guide,x,load,index,timestamp,p,stop,stats,cost,best))continue;
        }
        if constexpr(AHC017_DESTS)''')
s=s[:a0]+t+s[a1:]
a='    std::uint64_t hash=1469598103934665603ULL;'
assert s.count(a)==1
s=s.replace(a,'''    const auto& sh=share17::profile;
    std::cerr<<"share_trigger="<<sh.trigger<<" share_offer="<<sh.proposal<<" share_miss="<<sh.no_menu
             <<" share_commit="<<sh.commits<<" share_multi="<<sh.used_multiple<<" share_edges="<<sh.retimed
             <<" share_join="<<sh.same_day_pair<<" share_lose="<<sh.no_safe<<" share_day="<<sh.actual_day_costs
             <<" share_cut="<<sh.closed<<" share_roots="<<sh.root_calls<<" share_rounds="<<sh.rounds
             <<" share_proof="<<sh.provable<<" share_cap="<<sh.cap<<" share_expired="<<sh.expired
             <<" share_raised="<<sh.lower_improved<<" share_gain="<<sh.gain<<' ';
'''+a)
(p/'engine-share.cpp').write_text(s)
