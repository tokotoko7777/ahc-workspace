#!/usr/bin/env python3
"""Paired fixed-work CPU as the tester and its waited solver; both full transcript and score must match."""
import argparse,csv,hashlib,json,re,resource,statistics
from pathlib import Path
from bench import official,replay
p=argparse.ArgumentParser()
for k in ('tools','inputs','meta','before','after','out'):p.add_argument(k,type=Path)
p.add_argument('--reps',type=int,default=3);p.add_argument('--head',type=int,default=0);p.add_argument('--skip-d2',action='store_true')
a=p.parse_args()
def cpu():
    t=resource.getrusage(resource.RUSAGE_CHILDREN)
    return t.ru_utime+t.ru_stime
arms=dict(ref=a.before.resolve(),fast=a.after.resolve())
h=lambda x:hashlib.sha256(x).hexdigest()
rows=[]
for case in (list(csv.DictReader(a.meta.open()))[:a.head or None]):
    if a.skip_d2 and int(case["D"])==2:continue
    data=(a.inputs/(case['file']+'.txt')).read_bytes()
    assert h(data)==case['input_sha256']
    fingerprints=set()
    for rep in range(a.reps):
        result={}
        order=['ref','fast']
        if (rep+int(case['file']))%2:order.reverse()
        for label in order:
            s=cpu();out,err,wall=official(a.tools.resolve(),arms[label],data)
            c=cpu()-s
            sc=replay(data,out)['absolute']
            assert sc==int(re.search(rb'(?m)^Score = (\d+)$',err)[1])
            fingerprints.add((sc,h(out)))
            rows.append(dict(file=case['file'],rep=rep,arm=label,score=sc,
                             cpu=f'{c:.8f}',wall=f'{wall:.8f}',output_sha256=h(out)))
        assert len(fingerprints)==1,(case,fingerprints)
with a.out.open('w') as f:
    w=csv.DictWriter(f,fieldnames=list(rows[0]),lineterminator='\n');w.writeheader();w.writerows(rows)
d={x:[float(r['cpu']) for r in rows if r['arm']==x] for x in arms}
print(json.dumps(dict(n=len(rows)//(2*a.reps),rep=a.reps,cpus={k:sum(v) for k,v in d.items()},
                      median_cpu={k:statistics.median(v) for k,v in d.items()},rows=len(rows))))
