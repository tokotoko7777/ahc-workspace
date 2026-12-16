#!/usr/bin/env python3
"""Post-audit summaries only. Never used to choose the source or cutoff."""
import argparse,csv,json,math,statistics
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument('cases',type=Path);p.add_argument('out',type=Path)
a=p.parse_args()
rows=[r for f in sorted(a.cases.glob('cases-*.csv')) for r in csv.DictReader(f.open())]
assert len(rows)==5000
out={}
def stat(J):
    valid=[int(r['candidate_score'])-int(r['incumbent_score']) for r in J]
    rd=[int(r['candidate_added'])-int(r['incumbent_added']) for r in J]
    ratio=[int(r['candidate_score'])/int(r['incumbent_score']) for r in J]
    worst=max(J,key=lambda r:int(r['candidate_score'])-int(r['incumbent_score']))
    return dict(n=len(J),win_tie_loss=[sum(z<0 for z in valid),sum(z==0 for z in valid),sum(z>0 for z in valid)],
        raw_delta=sum(valid),rank_gain=sum(rd),rank_gain_without_best=sum(rd)-max(0,max(rd)),
        winner_gap=sum(int(r['candidate_winner_added'])-int(r['candidate_added']) for r in J),
        rank_ceiling=len(J)*10**8-sum(int(r['candidate_added']) for r in J),
        verified_same_dialogue=sum(r['incumbent_output_sha256']==r['candidate_output_sha256'] for r in J),
        relative_geo=math.exp(statistics.mean(map(math.log,ratio))),median=statistics.median(ratio),
        worst_absolute_change=dict(before=int(worst['incumbent_score']),after=int(worst['candidate_score']),
                                   N=int(worst['N']),D=int(worst['D']),Q=int(worst['Q'])))
for name,f in [('targeted',lambda n,d,q:3*n<=q<10*n and d<=7),
               ('outside_targeted',lambda n,d,q:not(3*n<=q<10*n and d<=7)),
               ('sparse',lambda n,d,q:q<3*n),('mid_D2',lambda n,d,q:3*n<=q<10*n and d==2),
               ('mid_D3_7',lambda n,d,q:3*n<=q<10*n and 3<=d<=7),
               ('mid_D8plus',lambda n,d,q:3*n<=q<10*n and 8<=d),
               ('high',lambda n,d,q:q>=10*n)]:
    out[name]=stat([r for r in rows if f(*(int(r[k]) for k in ('N','D','Q')))])
assert out['outside_targeted']['n']==out['outside_targeted']['verified_same_dialogue']
a.out.write_text(json.dumps(out,indent=2)+'\n')
print(json.dumps(out,indent=2))
