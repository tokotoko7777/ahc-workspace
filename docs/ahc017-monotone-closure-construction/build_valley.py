#!/usr/bin/env python3
"""Try a bounded reversible excursion out of an otherwise downhill-only basin."""
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'cache_only.cpp').read_text()
needle='namespace floor17 {\nstruct Floor'
assert s.count(needle)==1
s=s.replace(needle,(p/'valley17.inc').read_text()+'\n'+needle)
lo=s.index(needle);hi=s.index('#ifndef AHC017_NO_MAIN',lo)
t=s[lo:hi]
def put(a,b):
 global t
 assert t.count(a)==1,(a,t.count(a))
 t=t.replace(a,b)
put('''    I64 cost=stats.sampled_before;
    for''','''    I64 cost=stats.sampled_before,bestcost=cost;
    valley17::Window win(AHC017_VALLEY?r.m:0);
    const auto begin=SearchClock::now();
    const auto midst=begin+(stop-begin)*57/100;
    const auto return_to=begin+(stop-begin)*76/100;
    for''')
put('''        int date[2]{p.da,p.db},opens[2]''','''        I64 ceiling=0;
        if constexpr(AHC017_VALLEY){
            bool open_window=AHC017_FIXED_PROPOSALS?
                stats.proposals>=AHC017_FIXED_PROPOSALS*57/100:(stats.proposals%64==0&&SearchClock::now()>=midst);
            if(win.phase==0&&open_window)win.open(p.a,p.db,g,x);
            bool end_window=AHC017_FIXED_PROPOSALS?
                stats.proposals>=AHC017_FIXED_PROPOSALS*76/100:(stats.proposals%64==0&&SearchClock::now()>=return_to);
            if(win.phase==1&&end_window){
                win.phase=2;
                for(auto& z:win.taboo)z=0;
                if(cost>bestcost){
                    ++valley17::stats.restored;
                    if(!AHC017_FIXED_PROPOSALS&&SearchClock::now()+std::chrono::milliseconds(80)>=stop)return best;
                    x=best;cost=bestcost;
                    std::fill(load.begin(),load.end(),0);for(int i:x)++load[i];
                    index=bundle17::Bucket(r.d,x);
                    for(int d=0;d<r.d;++d){
                        ++timestamp[d];
                        for(int i=0;i<n;++i)if(!sys.initialize(cache[d*n+i],sites.source[i],d))return best;
                    }
                    // The sampled proposal referred to the abandoned schedule.
                    continue;
                }
            }
            ceiling=win.edge_limit(p,stats.proposals,cost-bestcost);
            if(ceiling>0)++valley17::stats.allowed;
        }
        int date[2]{p.da,p.db},opens[2]''')
put('''            if(current_lower>0)abort=true;''','''            if(current_lower>ceiling)abort=true;''')
put('''        if(!ok||abort||delta>0||(delta==0&&(rng.next()&3)!=0)){''','''        const bool paid=AHC017_VALLEY&&ok&&!abort&&delta>0&&win.admit(delta,ceiling);
        if(!ok||abort||(delta>0&&!paid)||(delta==0&&(rng.next()&3)!=0)){''')
put('''        if(delta<0)best=x;''','''        if constexpr(AHC017_VALLEY){
            if(delta<0)win.record(-delta);
            if(paid){
                ++valley17::stats.uphill;valley17::stats.losses+=delta;win.accepted(p,stats.proposals);
            }
            const I64 beyond=cost-bestcost;
            valley17::stats.min_window=std::max(valley17::stats.min_window,beyond);
            if(beyond<0){
                ++valley17::stats.lowered;
                valley17::stats.gains-=beyond;bestcost=cost;best=x;
            }
        }else if(delta<0)best=x;''')
s=s[:lo]+t+s[hi:]
a='    std::uint64_t hash=1469598103934665603ULL;'
assert s.count(a)==1
s=s.replace(a,'''    const auto& vp=valley17::stats;
    std::cerr<<"valley_window="<<vp.transition<<" valley_allow="<<vp.allowed<<" valley_raise="<<vp.uphill
             <<" valley_restore="<<vp.restored<<" valley_drop="<<vp.lowered<<" valley_spent="<<vp.losses
             <<" valley_net="<<vp.gains<<" valley_max="<<vp.min_window<<' ';
'''+a)
(p/'engine-valley.cpp').write_text(s)
