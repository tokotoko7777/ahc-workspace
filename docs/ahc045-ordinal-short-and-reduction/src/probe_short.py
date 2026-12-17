#!/usr/bin/env python3
import argparse,csv,hashlib,math,subprocess
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('cohort',type=Path);p.add_argument('dest',type=Path)
o=p.parse_args()
R=Path(__file__).resolve().parent.parent
exe=R/'build/ordinal-short-probe';o.dest.mkdir(parents=True)
h=(R/'src/study_hub.py').read_text()
exec(h[h.index('def K('):h.index('def scores(')],globals())
rec=[]
for r in csv.DictReader((o.cohort/'manifest.csv').open()):
    k=r['file'];b=(o.cohort/'in'/(k+'.txt')).read_bytes()
    assert hashlib.sha256(b).hexdigest()==r['input_sha']
    rows=b.splitlines();n,m,Q,L,W=map(int,rows[0].split())
    pub=b'\n'.join(rows[:n+2])+b'\n'
    xy=[tuple(map(int,z.split()))for z in rows[n+2:]]
    q=subprocess.check_output([exe,'plan'],input=pub).splitlines()
    s=int(q[0]);assert s==len(q)-1
    if s<3:continue
    tape=pub+q[0]+b'\n'
    for q1 in q[1:]:
        sz,*ids=map(int,q1.split())
        assert 2<=sz<=L and len(set(ids))==len(ids)==sz
        tape+=q1+b'\n'+b''.join(f'{x} {y}\n'.encode() for _,x,y in K(xy,ids))
    text=subprocess.check_output([exe],input=tape).decode().splitlines()
    assert len(text)==6
    for ln in text:
        rr=dict(zip('repeat arm queries ranks grad_cpu_us fit_cpu_us ordinal_violations ordinal_gaps selected visited samples bounds lengths checks accepted'.split(),map(int,ln.split()),strict=True))
        rec.append(r|rr|dict(tape_sha=hashlib.sha256(tape).hexdigest()))
    print(k,s,flush=True)
assert rec
with (o.dest/'probe.csv').open('w')as f:
    w=csv.DictWriter(f,fieldnames=list(rec[0]));w.writeheader();w.writerows(rec)
