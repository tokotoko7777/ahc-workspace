#!/usr/bin/env python3
from pathlib import Path
import csv,json,sys,statistics
p=Path(sys.argv[1]);rowsall=list(csv.DictReader((p/'scores.csv').open()))
table={}
for r in rowsall:
    row=table.setdefault(r['case'],{})
    assert r['arm'] not in row
    row[r['arm']]=r
    for k in ('index','T','D','score','pours','ops','integer','coarse','adj','chosen','covered','mixed','tried','accepted','prep_us','greedy_us','adj_us','emit_us','total_us','total_wall_us'):
        r[k]=int(r[k])
    r['wall_s']=float(r['wall_s'])
assert len(rowsall)==48 and len(table)==12 and rowsall[0]['arm']=='A'
sets={k:[r for r in table.values() if r['A']['group'].endswith(k)] for k in ('nat','short','expensive')}
assert [len(sets[k]) for k in ('nat','short','expensive')]==[6,3,3]
def compare(x,y,cases):
    d=[c[y]['score']-c[x]['score'] for c in cases]
    base=sum(c[y]['score'] for c in cases)
    worst=max(-v/c[y]['score'] for v,c in zip(d,cases))
    return dict(base=base,trial=base-sum(d),gain=sum(d),pct=100*sum(d)/base,
       wins=sum(v>0 for v in d),ties=d.count(0),losses=sum(v<0 for v in d),
       max_excluded=sum(d)-max(d),worst_pct=100*max(0,worst),
       worst_case=min(zip(d,cases),key=lambda t:t[0])[1][x]['case'])
by_mode={}
for a in 'ABCD':
    rows=[r[a] for r in table.values()]
    t=[r['wall_s'] for r in rows]
    assert len(t)==12 and all([r['ops']<=r['T'] for r in rows])
    by_mode[a]=dict(total_score=sum(r['score'] for r in rows),worst_wall=max(t),median_wall=statistics.median(t),
         integer=sum(r['integer'] for r in rows),chosen=sum(r['chosen'] for r in rows),
         max_build_us=max(r['total_us'] for r in rows),
         min_complete=min(r['covered'] for r in rows),max_complete=max(r['covered'] for r in rows),
         complete=sum(int(r['covered']==1000 and r['tried']==6000) for r in rows),
         finite=sum(0<r['coarse']<2**63-1 for r in rows),
         total_ops=sum(r['ops'] for r in rows),total_pours=sum(r['pours'] for r in rows))
arms={}
for a in 'CD':
    results={}
    for b in 'AB':
        full=compare(a,b,list(table.values()))
        groups={k:compare(a,b,v) for k,v in sets.items()}
        ok=(full['pct']>=0.50 and full['wins']>=3 and full['worst_pct']<=2
            and groups['nat']['gain']>0 and groups['nat']['max_excluded']>0
            and groups['short']['pct']>=-.20 and groups['expensive']['pct']>=-.20)
        results[b]=dict(full=full,groups=groups,passed=ok)
    arms[a]=dict(against=results,pass_basic=all(z['passed'] for z in results.values()))
dc=compare('D','C',list(table.values()))
# Within each D run, compare to the counterfactual unadjusted plan or
# its integer fallback; independent of C timer and integer trajectory.
actual=[r for r in rowsall if r['arm']=='D']
coarse=[min(r['coarse'],r['integer']) for r in actual]
difference=[c-r['score'] for r,c in zip(actual,coarse)]
assert min(difference)>=0
d_same=dict(better=sum(g>0 for g in difference),delta=sum(difference),coarse=sum(coarse),fine=sum(r['score'] for r in actual))
wall=rowsall  # named raw rows
wall_ok=max(x['wall_s'] for x in wall)<=2.60
valid_bound=all(row['max_build_us']<=35000 for row in by_mode.values())
keep='none'
if wall_ok and valid_bound:
    if arms['D']['pass_basic'] and dc['gain']>0 and d_same['better']>=3:keep='adj'
    elif arms['C']['pass_basic']:keep='coarse'
report=dict(rows=len(rowsall),max_wall_pass=wall_ok,budget_pass=valid_bound,selected=keep,arms=arms,d_vs_c=dc,d_same_run=d_same,
            modes=by_mode,b_vs_a=compare('B','A',list(table.values())))
(p/'report.json').write_text(json.dumps(report,indent=2,sort_keys=True)+'\n')
print(json.dumps(report,indent=2,sort_keys=True))
