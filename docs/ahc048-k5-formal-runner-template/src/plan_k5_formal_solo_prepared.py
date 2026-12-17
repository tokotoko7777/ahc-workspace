#!/usr/bin/env python3
"""Pre-register fresh timing probes only. Do not read or run a formal case."""
import csv,hashlib,json,subprocess,sys
from pathlib import Path
assert len(sys.argv)==2 and sys.argv[1]=='authorized-probes-only'
gate=Path('run/k5-widegate/summary.json')
raw=gate.read_bytes()
assert json.loads(raw)['wide_gate_pass'], 'This template must wait for a passed wide gate and parent authorization'
root=Path('run/k5-formal-probe-plan');root.mkdir(exist_ok=False)
spec=[
 ('k5-boundary',3,5,14005,10000),
 ('k5-long-high',1,5,64000,10000),
 ('k5-long-low',1,5,64000,10),
 ('k5-off',1,5,14004,None),
 ('k4-active',1,4,12004,None),
 ('k4-off',1,4,4000,None),
 ('k20-off',1,20,16000,None),
]
record=[]
for key,n,k,T,D in spec:
    name='k5-formal-probe-'+key
    cohort=Path('run')/name
    cmd=['python3','stage/cases.py',str(cohort),name,'--count',str(n),'--K',str(k),'--T',str(T)]
    if D is not None:cmd+=['--D',str(D)]
    subprocess.run(cmd,check=True)
    r=list(csv.DictReader((cohort/'meta.csv').open()))
    assert len(r)==n
    for v in r:
        f=cohort/'in'/(v['file']+'.txt')
        b=f.read_bytes()
        h=hashlib.sha256(b).hexdigest()
        assert h==v['sha256']
        N0,K0,H0,T0,D0=map(int,b.splitlines()[0].split())
        assert (N0,K0,H0,T0,D0)==(20,k,1000,T,int(v['D']))
        assert D is None or D0==D
        record.append(dict(file=f'solo-{len(record):02}',input_sha=h,input_path=str(f.resolve()),seed=v['seed'],K=k,T=T,D=D0,label=key))
assert len(record)==len({x['seed'] for x in record})==len({x['input_sha'] for x in record})==9
assert sum(x['K']==5 and x['T']>=14005 for x in record)==5
with (root/'solo.csv').open('x') as f:
    w=csv.DictWriter(f,record[0].keys());w.writeheader();w.writerows(record)
(root/'source_wide_gate.sha256').write_text(hashlib.sha256(raw).hexdigest()+'  '+str(gate)+'\n')
