#!/usr/bin/env python3
"""Preregister solo metadata only; no solver or official suite interaction."""
import csv,hashlib,sys
from pathlib import Path
p=Path(sys.argv[1]);cohorts=list(map(Path,sys.argv[2:]))
assert len(cohorts)==5
data=[list(csv.DictReader((x/'meta.csv').open())) for x in cohorts]
assert [len(x) for x in data]==[3,3,1,1,1]
rows=[]
for i,(d,rs) in enumerate(zip(cohorts,data,strict=True)):
 for r in rs:
    f=(d/'in'/f"{r['file']}.txt").resolve()
    buf=f.read_bytes();h=hashlib.sha256(buf).hexdigest()
    assert h==r['sha256']
    N,K,H,T,D=map(int,buf.splitlines()[0].split());assert N==20 and H==1000
    assert (K,T)==[(4,12004),(4,64000),(4,4000),(4,12003),(20,16000)][i]
    assert i!=0 or D==10000
    rows.append(dict(file=f"solo-{len(rows):02}",seed=r['seed'],input_path=str(f),input_sha=h,
                     K=K,T=T,D=D,cohort=d.name))
assert len({r['input_sha'] for r in rows})==len({r['seed'] for r in rows})==9
with p.open('x') as f:
    w=csv.DictWriter(f,rows[0].keys());w.writeheader();w.writerows(rows)
