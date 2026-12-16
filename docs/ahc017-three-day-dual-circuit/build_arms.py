#!/usr/bin/env python3
"""Inline the common experimental code in our historical, self-contained solver."""
from pathlib import Path
import argparse
p=argparse.ArgumentParser()
p.add_argument('out',type=Path);p.add_argument('--arm',type=int,choices=(0,1,2),default=0)
p.add_argument('--refit',type=int,choices=(0,1,2,3),default=0)
p.add_argument('--define',action='append',default=[])
a=p.parse_args()
h=Path(__file__).resolve().parent
s=(h/'cache_only.cpp').read_text()
marker='namespace floor17 {'
assert s.count(marker)==1
s=s.replace(marker,(h/'dual17.inc').read_text()+'\n'+(h/'compound17.inc').read_text()+'\n'+marker)
i=s.index(marker);x,s=s[:i],s[i:]
def put(old,new):
    global s
    assert s.count(old)==1,old
    s=s.replace(old,new)
put('cut_screen17::Profile& proof,eligibility17::More& extra){','cut_screen17::Profile& proof,eligibility17::More& extra,compound17::Metrics& compound,const std::vector<std::pair<int,int>>& xy){')
put('    I64 cost=stats.sampled_before;\n    for(','''    I64 cost=stats.sampled_before;
#if AHC017_COMPOUND
    compound17::Work batch(g,sites,x,cache,sys,index,guide,compound,xy);
    const TP mix_start=stop-std::chrono::milliseconds(AHC017_COMPOUND_START);
#endif
    for(''')
put('        const bool guided=AHC017_GUIDE&&selection.next()%100<AHC017_GUIDE;', '''#if AHC017_COMPOUND
        if(stats.proposals%AHC017_COMPOUND_INTERVAL==0 &&
           (AHC017_FIXED_PROPOSALS ? stats.proposals>=4000 : SearchClock::now()>=mix_start)){
            if(batch.attempt(AHC017_COMPOUND,stop,timestamp,cost)){
                ++stats.accepted;
                best=x;
            }
        }
#endif
        const bool guided=AHC017_GUIDE&&selection.next()%100<AHC017_GUIDE;''')
put('''            ++timestamp[date[j]];
            for(int i=0;i<n;++i)sys.commit''','''            ++timestamp[date[j]];
#if AHC017_COMPOUND
            I64 change=0;
            for(int i=0;i<n;++i)change+=I64(sites.weight[i])*(patch[2*i+j].sum-cache[date[j]*n+i].sum);
            batch.day_total[date[j]]+=change;
#endif
            for(int i=0;i<n;++i)sys.commit''')
put('cut_screen17::Profile screen;eligibility17::More eligibility;','cut_screen17::Profile screen;eligibility17::More eligibility;compound17::Metrics compound;')
put('floor17::search(r,g,sources,start,cutoff,stats,ped,screen,eligibility)', 'floor17::search(r,g,sources,start,cutoff,stats,ped,screen,eligibility,compound,xy)')
put('<<" ehit="<<eligibility.hit', '''<<" groups="<<compound.calls<<" elig="<<compound.eligible<<" terms="<<compound.evals<<" batch_no="<<compound.disconnected
             <<" possible="<<compound.guesses<<" connected_assignments="<<compound.certified<<" groups_yes="<<compound.accepted
             <<" all_three="<<compound.three<<" group_gain="<<compound.gain<<" group_ns="<<compound.nanoseconds
             <<" group_late="<<compound.timeout<<" reprice="<<compound.replay_terms<<" anchors="<<compound.anchors
             <<" ehit="<<eligibility.hit''')
s=x+s
defs=[f'AHC017_COMPOUND={a.arm}',f'AHC017_COMPOUND_REFIT={a.refit}',*a.define]
a.out.write_text(''.join(f'#define {k} {v}\n' for k,v in [z.split('=',1) for z in defs])+s)
