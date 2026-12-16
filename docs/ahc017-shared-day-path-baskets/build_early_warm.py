#!/usr/bin/env python3
"""Allocate genuinely costly early neighboring repairs jointly or use them as lookahead only."""
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'engine-warm-tail.cpp').read_text()
a='namespace warmtail17 {'
assert s.count(a)==1
s=s.replace(a,'''#ifndef AHC017_WARM_EARLY
#define AHC017_WARM_EARLY 0
#endif
#ifndef AHC017_WARM_LOOK
#define AHC017_WARM_LOOK 0
#endif
'''+a)
a='''        for(int d=0;d<w.q;++d)if(plan.group[d]){
            const int day=w.date[d];'''
b='''        if constexpr(AHC017_WARM_LOOK){
            // Use the lookahead only to pick the pivot day. Do not close
            // its partner at all: re-price this one strict legal closure
            // against the unmodified state and leave the other edge's slot open.
            int j=0;while(j<w.q&&!(plan.group[j]&1u))++j;
            assert(j<w.q);
            const int e=w.edge[0],d=w.date[j];
            colors[e]=d;
            I64 cost=0;
            for(int i=0;i<nr;++i){
                if((i%4)==0&&SearchClock::now()>=until){colors[e]=-1;return false;}
                auto& q=tail_patch[i];
                const auto& ref=table[d*nr+i];
                sparse17::ledger(work,ref,d,-1,e,q,updates);
                if(!q.connected){colors[e]=-1;return false;}
                cost+=I64(weight[i])*(q.sum-ref.sum);
            }
            ++loads[d];assert(loads[d]<=soft);
            for(int i=0;i<nr;++i)work.commit(table[d*nr+i],tail_patch[i]);
            ++stat.placed;++warmtail17::prof.placed;
            warmtail17::prof.cost+=cost;
            return true;
        }
        for(int d=0;d<w.q;++d)if(plan.group[d]){
            const int day=w.date[d];'''
assert s.count(a)==1
s=s.replace(a,b)
a='''        if constexpr(AHC017_WARM_TAIL)if(pos*100>=r.m*AHC017_WARM_TAIL_PERCENT&&pos+2<r.m&&
            SearchClock::now()+std::chrono::milliseconds(155)<until){
            if(tail(pos,3)){pos+=3;continue;}
        }'''
b='''        if constexpr(AHC017_WARM_TAIL){
            constexpr int width=AHC017_WARM_EARLY?2:3;
            const bool window=AHC017_WARM_EARLY?pos*100<r.m*AHC017_WARM_EARLY:pos*100>=r.m*AHC017_WARM_TAIL_PERCENT;
            if(window&&pos+width<=r.m&&SearchClock::now()+std::chrono::milliseconds(220)<until) {
                if(tail(pos,width)){pos+=AHC017_WARM_LOOK?1:width;continue;}
            }
        }'''
assert s.count(a)==1
s=s.replace(a,b)
(p/'engine-early-warm.cpp').write_text(s)
