"""Apply the frozen criteria to complete, independently verified result tables."""
from argparse import ArgumentParser
from collections import defaultdict,Counter
from pathlib import Path
import csv,json
P=ArgumentParser()
P.add_argument("root",type=Path)
P.add_argument("--controls",nargs="+",required=True)
a=P.parse_args()
assert {'old','old_more','shadow'}<=set(a.controls)<= {'old','old_more','shadow','current_hybrid'} and len(set(a.controls))==len(a.controls)
N=(("nat",60),("sparse",14),("mid",16),("many",16),("narrow",12))
data={}
for split,n in N:
    A={k:{} for k in ['candidate',*a.controls]}
    z=a.root/f'dev/hold_{split}/manifest.json'
    keys={r['seed']:r['sha256'] for r in json.loads(z.read_text())['rows']}
    assert len(keys)==n
    for row in csv.DictReader((a.root/f'results/hold_{split}.csv').open()):
        k=row['arm'];s=row['seed']
        assert s not in A[k] and row['input_sha']==keys[s]
        assert 0<int(row['score']) and 0<=int(row['queries'])<=int(row['q'])==400
        assert int(row['exact_small'])+int(row['subset_small'])==int(row['eligible_small'])
        assert float(row['wall'])<2
        A[k][s]=row
    assert all(set(t)==set(keys) for t in A.values())
    data[split]=A
assert sum(n for _,n in N)==len(set.union(*(set(A['candidate']) for A in data.values())))
passes=True; report={}
for ref in a.controls:
    result={};hard=0
    for split,A in data.items():
        now=A['candidate'];R=A[ref]
        pair=[(s,int(now[s]['score']),int(R[s]['score'])) for s in now]
        changes=[b-c for s,b,c in pair]
        ct=Counter('w' if d<0 else 'l' if d>0 else 't' for d in changes)
        total=sum(c for s,b,c in pair);delta=sum(changes);trim=delta-min(changes)
        worst=max(pair,key=lambda x:(x[1]-x[2])/x[2])
        newtime=max(float(r['wall']) for r in now.values())
        status=newtime<=1.85
        if split=="nat":
            if ref in {'old','old_more','current_hybrid'}:
                threshold=100 if ref in {'old','old_more'} else 20
                status&=(10000*delta<=-threshold*total and trim<0 and ct['w']>ct['l'])
            else:
                status&=delta<0
            if ref=='old':
                status&=all(100*(b-c)<=3*c for s,b,c in pair)
        else:
            hard+=delta
            if ref=="old":status&=10000*delta<=30*total
        passes&=status
        result[split]=dict(expected=len(pair),score=sum(b for s,b,c in pair),reference=total,delta=delta,pct=100*delta/total,
            w=ct['w'],t=ct['t'],l=ct['l'],trim=trim,worst_seed=worst[0],worst_pct=100*(worst[1]-worst[2])/worst[2],
            wall=newtime,pass_gate=status,q=sum(int(r['queries']) for r in now.values()),q_reference=sum(int(r['queries']) for r in R.values()))
    result['hard_pooled_delta']=hard;result['hard_pooled_pass']=hard<0;passes&=hard<0
    report[ref]=result
print(json.dumps(dict(adopted=passes,cases=sum(n for _,n in N),report=report),indent=2))
raise SystemExit(0 if passes else 1)
