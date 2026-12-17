#!/usr/bin/env python3
"""Same fixed old policy full early query cap; four equal-knobs assignment decoders."""
import argparse,csv,hashlib,math,subprocess
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument('cohort',type=Path);p.add_argument('dest',type=Path)
a=p.parse_args()
ROOT=Path(__file__).resolve().parent.parent
a.dest.mkdir(parents=True)
# These scoring helpers use only official-generated data on the evaluator side.
# Import only the definitions, without the independent hub CLI.
h=(ROOT/'src/study_hub.py').read_text()
exec(h[h.index('def K('):h.index('rows=[]')],globals())
rows=[]
for r in csv.DictReader((a.cohort/'manifest.csv').open()):
    key=r['file']
    inp=(a.cohort/'in'/(key+'.txt')).read_bytes()
    assert hashlib.sha256(inp).hexdigest()==r['input_sha']
    raw=inp.splitlines();n,m,Q,L,W=map(int,raw[0].split())
    sizing=list(map(int,raw[1].split()));pub=b'\n'.join(raw[:n+2])+b'\n'
    xy=[tuple(map(int,z.split()))for z in raw[n+2:]]
    assert len(sizing)==m and len(xy)==n
    executable=ROOT/'build/early-condition-study'
    plan=subprocess.check_output([executable,'plan'],input=pub)
    k,*s=plan.splitlines();k=int(k);assert k==len(s)<=Q
    if k<3:
        rows.append(r|dict(active=0,queries=k,arm='inactive',plain=-1,post_small=-1,ideal_mst=-1,tape_sha='',out_sha=''))
        continue
    tape=pub+f'{k}\n'.encode()
    for q in s:
        h,*ids=map(int,q.split())
        assert h==len(ids)==len(set(ids)) and 2<=h<=L and min(ids)>=0 and max(ids)<n
        tape+=q+b'\n'+b''.join(f'{x} {y}\n'.encode()for _,x,y in K(xy,ids))
    z=subprocess.run([executable],input=tape,check=True,capture_output=True,timeout=25)
    (a.dest/(key+'.stderr')).write_bytes(z.stderr)
    it=iter(z.stdout.splitlines())
    for arm in ('stock','long','reject','axis'):
        assert next(it)==('ARM '+arm).encode()
        g,cost,small,mst=scores(xy,sizing,it,L)
        rows.append(r|dict(active=1,queries=k,arm=arm,plain=cost,post_small=small,ideal_mst=mst,
                           tape_sha=hashlib.sha256(tape).hexdigest(),out_sha=hashlib.sha256(z.stdout).hexdigest()))
    assert next(it,None) is None
    print(key,k,flush=True)
with (a.dest/'results.csv').open('w') as f:
    w=csv.DictWriter(f,fieldnames=rows[0]);w.writeheader();w.writerows(rows)
