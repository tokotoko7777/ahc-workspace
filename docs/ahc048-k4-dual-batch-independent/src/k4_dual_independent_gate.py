#!/usr/bin/env python3
import csv,json,statistics,sys
from pathlib import Path
p=Path(sys.argv[1]);choice=sys.argv[2];arm={'portfolio':'D','q19':'C'}[choice]
rr=list(csv.DictReader((p/'scores.csv').open()))
cases={}
for r in rr:
    d=cases.setdefault(r['case'],{})
    assert r['arm'] not in d
    d[r['arm']]=r
    for k in ('K','T','D','score','ops','pours','integer','applicable','chosen','q19_done','q38_done','q19','q38','build_us'):
        r[k]=int(r[k])
    r['wall_s']=float(r['wall_s'])
assert len(rr)==144 and len(cases)==48 and all(set(x)=={'A','B',arm} for x in cases.values())
groups={k:[x for x in cases.values() if x['A']['group'].endswith('-'+k)] for k in
        ('nat','boundary','expensive','short','edge','other5','other7','other13','other20')}
assert [len(x) for x in groups.values()]==[24,8,8,2,2,1,1,1,1]
yes=[x for x in cases.values() if x['A']['applicable']]
no=[x for x in cases.values() if not x['A']['applicable']]
assert len(yes)==40 and len(no)==8
def compare(a,b,x):
    d=[r[b]['score']-r[a]['score'] for r in x]
    base=sum(r[b]['score'] for r in x)
    return dict(n=len(x),gain=sum(d),base=base,cand=base-sum(d),pct=100*sum(d)/base,
           max_excluded=sum(d)-max(d),wins=sum(v>0 for v in d),ties=d.count(0),losses=sum(v<0 for v in d),max_drop=max(0,-min(d)),
           worst=max(0,max(-v/g[b]['score'] for v,g in zip(d,x)))*100)
aa={}
checks=[]
for b in 'AB':
    tab={g:compare(arm,b,x) for g,x in groups.items()}
    pooled=compare(arm,b,yes)
    c=pooled['losses']==0 and pooled['wins']>=32 and pooled['max_excluded']>0 and tab['nat']['pct']>=15 and tab['nat']['max_excluded']>0 and tab['boundary']['pct']>=5 and tab['expensive']['pct']>=5
    aa[b]=dict(eligible=pooled,groups=tab,pass_score=c);checks.append(c)
outside=all(len({r['output_sha'] for r in x.values()})==1 for x in no)
complete=all(r['q19_done']==r['q38_done']==1000 and r['q19']<2**63-1 and r['q38']<2**63-1 for a in 'B'+arm for x in yes for r in [x[a]])
w=max(r['wall_s'] for r in rr);t=max(r['build_us'] for r in rr)
pick=[x[arm] for x in yes]
same=[min(q['integer'],q['q19'])-q['score'] for q in pick]
assert min(same)>=0
same_pass=choice=='q19' or sum(v>0 for v in same)>=20
material_ok=all(q['pours']<=1003 and q['ops']<=q['T'] for q in pick if q['chosen'])
summary=dict(independent_pass=all(checks) and outside and complete and w<=2.60 and t<=80000 and same_pass and material_ok,
    choice=choice,comparisons=aa,outside_identical=outside,complete=complete,max_solver_wall=w,max_build_us=t,
    materials_check=material_ok,d_same_run_wins=sum(x>0 for x in same),d_same_run_gain=sum(same),
    q19_count=sum(r['chosen']==19 for r in pick),q38_count=sum(r['chosen']==38 for r in pick),
    wall_by_arm={a:max(x[a]['wall_s'] for x in cases.values()) for a in 'AB'+arm},
    incumbent_shadow=compare('B','A',yes))
(p/'summary.json').write_text(json.dumps(summary,indent=2,sort_keys=True)+'\n')
print(json.dumps(summary,indent=2,sort_keys=True))
