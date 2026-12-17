#!/usr/bin/env python3
"""Postmortem accounting only. Exact additive terms; not a causal decomposition."""
from pathlib import Path
import statistics,csv,sys,json,random,hashlib
from summary import collect
split=sys.argv[1]
def group(rows,ref='old_audit',arm='nominee'):
    n=len(rows)
    if n==0:return dict(n=0)
    def alt(r,k):return int(r[ref][k])-int(r[arm][k])
    def accum(c,key):return sum(int(v[c][key]) for v in rows)
    a=accum(ref,'score');b=accum(arm,'score')
    d0=sum(alt(r,'initial') for r in rows)
    d1=sum(alt(r,'final_mst')-alt(r,'initial') for r in rows)
    d2=sum(alt(r,'score')-alt(r,'final_mst') for r in rows)
    assert a-b==d0+d1+d2
    worse=max(rows,key=lambda v:int(v[arm]['score'])/int(v[ref]['score']))
    return dict(n=n,old=a,new=b,saved=a-b,raw_pct=(b/a-1)*100,initial_save=d0,late_repartition_save=d1,
                wire_save=d2,initial_old=accum(ref,'initial'),initial_new=accum(arm,'initial'),old_wire_gap=a-accum(ref,'final_mst'),new_wire_gap=b-accum(arm,'final_mst'),
                new_wire_gap_pct=100*(1-accum(arm,'final_mst')/b),q_changed=accum(arm,'queries')-accum(ref,'queries'),early_changed=accum(arm,'early')-accum(ref,'early'),
                worst=dict(file=worse[ref]['file'],seed=worse[ref]['seed'],m=int(worse[ref]['m']),l=int(worse[ref]['l']),old=int(worse[ref]['score']),new=int(worse[arm]['score']),initial_save=alt(worse,'initial'),late_save=alt(worse,'final_mst')-alt(worse,'initial'),wire_save=alt(worse,'score')-alt(worse,'final_mst')))
def strata(g):
    out={'all':group(g)}
    for k,b in dict(m=[(1,49),(50,149),(150,299),(300,400)],l=[(3,6),(7,10),(11,15)]).items():
        for lo,hi in b:out[f'{k}{lo}-{hi}']=group([v for v in g if lo<=int(v['nominee'][k])<=hi])
    out['old_eligible']=group([v for v in g if int(v['nominee']['scope'])])
    out['extended']=group([v for v in g if not int(v['nominee']['scope']) and int(v['nominee']['l'])>=7])
    out['inactive']=group([v for v in g if not int(v['nominee']['scope']) and int(v['nominee']['l'])<7])
    out['old_zero_diagnostic']=group([v for v in g if int(v['old_audit']['scope']) and not int(v['old_audit']['early'])])
    return out
def uncertainty(rows,k):
    # Per-input paired bootstrap. Does not estimate noise due to the solver timer.
    xs=[(int(v[k]['score']),int(v['nominee']['score'])) for v in rows]
    pr=random.Random(228513);n=len(xs)
    diffs=[]
    for _ in range(10000):
        z=[xs[pr.randrange(n)] for _ in range(n)]
        diffs.append(100*(sum(b for a,b in z)/sum(a for a,b in z)-1))
    diffs.sort()
    return dict(effect=100*(sum(b for a,b in xs)/sum(a for a,b in xs)-1),lo=diffs[249],hi=diffs[9749])
files=sorted(Path('results').glob(split+'-*.csv'));total=list(collect(files).values())
normal=[p for p in files if 'nat' in p.name]
representative=list(collect(normal).values())
assert all('nominee' in v and 'match' in v for v in total)
out=dict(overall=strata(total),natural=strata(representative),natural_interval={k:uncertainty(representative,k) for k in representative[0] if k!='nominee'})
path=Path('results')/(split+'-accounting.json')
path.write_text(json.dumps(out,indent=2)+'\n')
for k,w in out['overall'].items():
    if w['n']:print(k,w['n'],w['initial_save'],w['late_repartition_save'],w['wire_save'],w['saved'],round(w['new_wire_gap_pct'],2))
print(out['natural_interval'])
