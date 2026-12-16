#!/usr/bin/env python3
"""Run only after source SHA and protocol gates have been stored."""
import argparse,csv,json,hashlib
from pathlib import Path
from statistics import median
from audit import verify_official, compare

def load(path,key):
    records={}
    for f in sorted(path.glob('*.csv')):
        for r in csv.DictReader(f.open()):
            i=int(r[key]);assert i not in records;records[i]=r
    assert set(records)==set(range(2000))
    return records

p=argparse.ArgumentParser()
for k in ['official','baseline','inputs','runs','output']:
    p.add_argument(k,type=Path)
a=p.parse_args()
spec,leader,_,ranks=verify_official(a.official)
old=load(a.baseline,'file');run=load(a.runs,'index')
out=[]
for j,(v,first) in enumerate(zip(spec,leader,strict=True)):
    prev,cur=old[j],run[j]
    raw=(a.inputs/f'{j:04}.txt').read_bytes()
    h=hashlib.sha256(raw).hexdigest()
    assert h==cur['input_sha256']==prev['input_sha256']
    assert v['seed']==cur['seed']==prev['seed'] and v['d']==prev['d']
    x=raw.split();K=int(x[43]);xs=list(map(int,x[44:]));assert len(xs)==K*2
    L=sum(e-s+1 for s,e in zip(xs[::2],xs[1::2],strict=True))
    assert L==int(v['L'])==int(prev['crop_area'])
    assert int(prev['winner'])==first and int(cur['score'])==25*int(cur['area'])
    assert float(cur['seconds'])<2
    out.append(dict(file=v['file'],seed=v['seed'],d=v['d'],crop_area=L,input_sha256=h,
        winner=first,prior=int(prev['candidate']),candidate=int(cur['score']),
        output_sha256=cur['output_sha256'],old_output_sha256=prev['output_sha256'],seconds=cur['seconds']))
base=[x['prior'] for x in out];cand=[x['candidate'] for x in out];assert sum(base)==1614347600
def desc(vals):
    tot=sum(vals)
    return dict(score=tot,place=1+sum(v>tot for v,n in ranks),gap=1782120500-tot,
        wtl_winner=compare(vals,leader),
        d={k:sum(x for x,y in zip(vals,out) if int(y['d'])==k) for k in range(1,5)})
result=dict(cases=len(out),participants=len(ranks),historical_top5=ranks[:5],baseline=desc(base),candidate=desc(cand),
            delta=sum(cand)-sum(base),wtl=compare(cand,base),exact_both_scorers=len(out),
            max_seconds=max(float(r['seconds']) for r in out),median_seconds=median(float(r['seconds']) for r in out))
a.output.mkdir(exist_ok=True,parents=True)
for i in range(0,2000,160):
    with (a.output/f'cases-{i//160:02}.csv').open('w',newline='') as f:
        w=csv.DictWriter(f,list(out[0]),lineterminator='\n');w.writeheader();w.writerows(out[i:i+160])
(a.output/'summary.json').write_text(json.dumps(result,indent=2)+'\n')
print(json.dumps(result,indent=2))
