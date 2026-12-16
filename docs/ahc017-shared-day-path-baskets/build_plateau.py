#!/usr/bin/env python3
"""Spend compound repair only during sustained lack of a strict improvement."""
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'engine-path-compact.cpp').read_text()
a='namespace floor17 {\nstruct Floor'
assert s.count(a)==1
reset=(p/'day_reset.inc').read_text().replace('assert(sys.initialize(base[i],s.source[i],-20));','if(!sys.initialize(base[i],s.source[i],-20))return false;')
s=s.replace(a,'''#ifndef AHC017_PLATEAU
#define AHC017_PLATEAU 1
#endif
#ifndef AHC017_PLATEAU_BOTH
#define AHC017_PLATEAU_BOTH 0
#endif
namespace plateau17 {
int detection=0,tries=0,path_wins=0,reset_wins=0,max_wait=0;
}
'''+reset+'\n'+a)
lo=s.index(a);hi=s.index('#ifndef AHC017_MONOTONE',lo);t=s[lo:hi]
def put(a,b):
 global t
 assert t.count(a)==1,(a,t.count(a))
 t=t.replace(a,b)
put('''    share17::Live shared(sites.count);''','''    share17::Live shared(sites.count);
    reset17::Reset broad(sites.count);
    int last_strict=0,next_trial=0,since_hit=0;''')
put('''            sites=next;cost=rebuild;''','''            sites=next;cost=rebuild;
            last_strict=stats.proposals;''')
put('''        if constexpr(AHC017_SHARE)if(stats.proposals%AHC017_SHARE_RATE==0&&
            (AHC017_FIXED_PROPOSALS||SearchClock::now()+std::chrono::milliseconds(6)<stop)){
            if(shared.attempt(r,g,sites,cache,sys,guide,x,load,index,timestamp,p,stop,stats,cost,best))continue;
        }''','''        if constexpr(AHC017_SHARE){
            const int quiet=stats.proposals-last_strict;
            plateau17::max_wait=std::max(plateau17::max_wait,quiet);
            const bool stuck=quiet>=std::max(224,r.m/4);
            plateau17::detection+=stuck;
            const bool trigger=AHC017_PLATEAU ? stuck&&stats.proposals>=next_trial : stats.proposals%AHC017_SHARE_RATE==0;
            if(trigger&&(AHC017_FIXED_PROPOSALS||SearchClock::now()+std::chrono::milliseconds(8)<stop)){
                next_trial=stats.proposals+AHC017_SHARE_RATE;
                ++plateau17::tries;++since_hit;
                bool used_wide=false;
                if constexpr(AHC017_PLATEAU_BOTH&&AHC017_PAIR_RESET){
                    if(since_hit>=6&&(AHC017_FIXED_PROPOSALS||SearchClock::now()+std::chrono::milliseconds(65)<stop)){
                        since_hit=0;used_wide=true;
                        if(broad.try_for(r,g,sites,cache,sys,guide,x,load,index,timestamp,p,stop,stats,cost,best)){
                            last_strict=stats.proposals;++plateau17::reset_wins;continue;
                        }
                    }
                }
                if(!used_wide&&shared.attempt(r,g,sites,cache,sys,guide,x,load,index,timestamp,p,stop,stats,cost,best)){
                    last_strict=stats.proposals;since_hit=0;++plateau17::path_wins;continue;
                }
            }
        }''')
put('''            expand(p,guided);continue;''','''            const auto before=cost;
            expand(p,guided);
            if(cost<before){last_strict=stats.proposals;since_hit=0;}
            continue;''')
put('''        if(delta<0)best=x;''','''        if(delta<0){best=x;last_strict=stats.proposals;since_hit=0;}''')
s=s[:lo]+t+s[hi:]
a='    const auto& sh=share17::profile;'
assert s.count(a)==1
s=s.replace(a,'''    std::cerr<<"plateau_detections="<<plateau17::detection<<" plateau_trials="<<plateau17::tries
             <<" plateau_path_wins="<<plateau17::path_wins<<" plateau_reset_wins="<<plateau17::reset_wins
             <<" plateau_maxwait="<<plateau17::max_wait<<" plateau_reset_trials="<<reset17::profile.attempt<<' ';
'''+a)
(p/'engine-plateau.cpp').write_text(s)
