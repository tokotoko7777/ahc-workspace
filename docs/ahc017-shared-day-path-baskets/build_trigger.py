#!/usr/bin/env python3
"""Concentrate compound trials on actual failed standard repairs rather than easy cases."""
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'engine-share-bounds.cpp').read_text()
a='namespace floor17 {\nstruct Floor'
assert s.count(a)==1
s=s.replace(a,'''#ifndef AHC017_SHARE_TRIGGER
#define AHC017_SHARE_TRIGGER 0
#endif
#ifndef AHC017_SHARE_FAILURE_PERIOD
#define AHC017_SHARE_FAILURE_PERIOD 101
#endif
'''+a)
lo=s.index(a);hi=s.index('#ifndef AHC017_MONOTONE',lo);t=s[lo:hi]
def put(a,b):
 global t
 assert t.count(a)==1,(a,t.count(a))
 t=t.replace(a,b)
put('''    bool rotated=false;
    for''','''    bool rotated=false;
    int failed_prior=0;
    for''')
put('''        if constexpr(AHC017_SHARE)if(stats.proposals%AHC017_SHARE_RATE==0&&''','''        if constexpr(AHC017_SHARE&&!AHC017_SHARE_TRIGGER)if(stats.proposals%AHC017_SHARE_RATE==0&&''')
put('''        if constexpr(AHC017_DESTS)if(!p.swap&&(AHC017_DESTS==1||destinations.next()%AHC017_DEST_RATE==0)){
            expand(p,guided);continue;
        }''','''        auto repair_failed=[&]{
            if constexpr(AHC017_SHARE&&AHC017_SHARE_TRIGGER){
                if(AHC017_SHARE_TRIGGER>=2&&!guided)return;
                if(++failed_prior%AHC017_SHARE_FAILURE_PERIOD!=0)return;
                if(!AHC017_FIXED_PROPOSALS&&SearchClock::now()+std::chrono::milliseconds(9)>=stop)return;
                if(AHC017_SHARE_TRIGGER>=3&&!rotated)return;
                shared.attempt(r,g,sites,cache,sys,guide,x,load,index,timestamp,p,stop,stats,cost,best);
            }
        };
        if constexpr(AHC017_DESTS)if(!p.swap&&(AHC017_DESTS==1||destinations.next()%AHC017_DEST_RATE==0)){
            const auto wins=stats.accepted;
            expand(p,guided);
            if constexpr(AHC017_SHARE&&AHC017_SHARE_TRIGGER)if(wins==stats.accepted)repair_failed();
            continue;
        }''')
put('''            if(!ok)++stats.bad;undo_move(x,p);continue;''','''            if(!ok)++stats.bad;
            undo_move(x,p);repair_failed();continue;''')
s=s[:lo]+t+s[hi:]
(p/'engine-share-trigger.cpp').write_text(s)
