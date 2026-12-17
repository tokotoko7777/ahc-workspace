#!/usr/bin/env python3
from pathlib import Path
import csv,json,statistics,sys
p=Path(sys.argv[1]);rr=list(csv.DictReader((p/'scores.csv').open()));by={}
for r in rr:
    for k in ['score','integer','q19','q38','chosen','K','T','D','applicable','q19_done','q38_done','q19_us','q38_us','build_us','pours','ops','selected_walls','selected_wraps','selected_pours']:
        r[k]=int(r[k])
    r['wall_s']=float(r['wall_s'])
    g=by.setdefault(r['case'],{});assert r['arm'] not in g;g[r['arm']]=r
assert len(rr)==72 and len(by)==18
names=('nat','wide','boundary','short','edge','other5','other13')
layers={k:[r for r in by.values() if r['A']['group'].endswith('-'+k)] for k in names}
assert [len(r) for r in layers.values()]==[6,3,3,2,2,1,1]
case_eligible=[r for r in by.values() if r['A']['applicable']==1]
case_guard=[r for r in by.values() if r['A']['applicable']==0]
assert len(case_eligible)==12 and len(case_guard)==6
def delta(a,b,cases):
    xs=[g[b]['score']-g[a]['score'] for g in cases]
    w=min(zip(xs,cases),key=lambda z:z[0])[1]
    ys=sum(g[b]['score'] for g in cases)
    return dict(base=ys,trial=ys-sum(xs),gain=sum(xs),median_gain=statistics.median(xs),gain_pct=100*sum(xs)/ys,
        max_excluded=sum(xs)-max(xs),wins=sum(x>0 for x in xs),losses=sum(x<0 for x in xs),ties=xs.count(0),
        worst_case=w[a]['case'],worst_dif=min(xs),worst_pct=100*max(0,max(-x/g[b]['score'] for x,g in zip(xs,cases))))
gates={};decision={};times={}
for a in 'CD':
    okay=[]
    ours={}
    for b in 'AB':
        cc={k:delta(a,b,v) for k,v in layers.items()}
        full=delta(a,b,case_eligible)
        ok=(cc['nat']['gain_pct']>=15 and cc['nat']['wins']>=4 and cc['nat']['max_excluded']>0
            and cc['wide']['gain_pct']>=5 and cc['boundary']['gain_pct']>=5 and full['losses']==0)
        ours[b]=dict(ok=ok,groups=cc,eligible=full,all=delta(a,b,list(by.values())))
        okay.append(ok)
    gates[a]=ours;decision[a]=all(okay)
d_against_c=delta('D','C',case_eligible)
actual=[g['D'] for g in case_eligible]
d_exact=[min(r['q19'],r['integer'])-r['score'] for r in actual]
assert min(d_exact)>=0
check_guard=all(len({r['output_sha'] for r in v.values()})==1 for v in case_guard)
all_complete=all(r['q19_done']==1000 and r['q38_done']==1000
                 and r['q19']<2**63-1 and r['q38']<2**63-1 for g in case_eligible for a,r in g.items() if a in 'BCD')
wall_ok=max(r['wall_s'] for r in rr)<=2.60
build_ok=max(r['build_us'] for r in rr)<=80000
can_run=wall_ok and build_ok and check_guard and all_complete
choose='none'
if can_run:
    if decision['D'] and d_against_c['gain']>0 and d_against_c['losses']==0 and sum(x>0 for x in d_exact)>=5:choose='portfolio'
    elif decision['C']:choose='q19'
for a in 'ABCD':
    x=[r[a] for r in by.values()]
    y=[r[a] for r in case_eligible]
    times[a]=dict(max_wall=max(g['wall_s'] for g in x),median_wall=statistics.median(g['wall_s'] for g in x),
        max_build=max(g['build_us'] for g in x),max_q19_us=max(g['q19_us'] for g in x),max_q38_us=max(g['q38_us'] for g in x),
        q19_chosen=sum(g['chosen']==19 for g in x),q38_chosen=sum(g['chosen']==38 for g in x),
        total_pours=sum(g['pours'] for g in y),max_ops=max(g['ops'] for g in y),total_ops=sum(g['ops'] for g in y))
z=dict(arms=gates,checks=len(rr),comparators_ok=decision,wall_ok=wall_ok,build_ok=build_ok,guard_identical=check_guard,
       candidate_allcomplete=all_complete,better_same_run_D=sum(x>0 for x in d_exact),
       gain_same_run_D=sum(d_exact),D_vs_C=d_against_c,selected=choose,times=times)
(p/'summary.json').write_text(json.dumps(z,sort_keys=True,indent=2)+'\n')
print(json.dumps(z,sort_keys=True,indent=2))
