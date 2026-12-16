#!/usr/bin/env python3
"""Spend extra destination evaluations only when an exact endpoint bound permits a better answer."""
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'engine-destination-bundle.cpp').read_text()
lo=s.index('namespace dest17 {\nstruct Profile'); hi=s.index('#ifndef AHC017_NO_MAIN',lo)
t=s[lo:hi]
def put(a,b):
 global t
 assert t.count(a)==1,(a,t.count(a))
 t=t.replace(a,b)
t=(p/'destination_bound.inc').read_text()+'\n'+t
put('''score_reuse=0;} stats;''','''score_reuse=0,bound_skip=0,late_skip=0;} stats;''')
put('''        if constexpr(AHC017_DESTS>1){
            for(int d=0;d<r.d;++d)''','''        auto listDays=[&]{
            if constexpr(AHC017_DESTS>1)for(int d=0;d<r.d;++d)''')
put('''            for(int i=0;i<n;++i)days[n_days++]=offered[i].d;
        }
        I64 a_delta=0;''','''            for(int i=0;i<n;++i)days[n_days++]=offered[i].d;
        };
        if constexpr(!AHC017_DST_LATE)listDays();
        I64 a_delta=0;''')
put('''            ++dest17::stats.source_runs;''','''            ++dest17::stats.source_runs;''') # preserve independent fixed-work instrumentation
put('''        for(int slot=0;slot<n_days;++slot){
            if(slot&& !AHC017_FIXED_PROPOSALS''','''        for(int slot=0;slot<n_days||AHC017_DST_LATE&&slot==1&&AHC017_DESTS>1&&offered.empty();++slot){
            if constexpr(AHC017_DST_LATE)if(slot==1&&offered.empty()){
                if(best_day>=0&&best_delta<=a_delta){++dest17::stats.late_skip;break;}
                listDays();if(n_days==1)break;
            }
            if(slot&& !AHC017_FIXED_PROPOSALS''')
put('''            x[e]=db;
            I64 value=a_delta;''','''            if constexpr(AHC017_DST_BOUND)if(slot){
                const I64 lower=a_delta+dstbound17::bound(g,sites,cache,x,db,e);
                if(lower>0||(best_day>=0&&lower>=best_delta)){
                    ++dest17::stats.bound_skip;continue;
                }
            }
            x[e]=db;
            I64 value=a_delta;''')
s=s[:lo]+t+s[hi:]
a='''<<" dest_source="<<d.source_runs<<" dest_reuse="<<d.score_reuse<<' ';'''
assert s.count(a)==1
s=s.replace(a,'''<<" dest_source="<<d.source_runs<<" dest_reuse="<<d.score_reuse
             <<" dest_boundskip="<<d.bound_skip<<" dest_lateskip="<<d.late_skip<<' ';''')
(p/'engine-destination-bound.cpp').write_text(s)
