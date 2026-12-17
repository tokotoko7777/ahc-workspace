#!/usr/bin/env python3
import argparse,csv,hashlib,subprocess
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('snapshots',type=Path);p.add_argument('out',type=Path);p.add_argument('--program',default='relocation-snapshot')
a=p.parse_args()
R=Path(__file__).resolve().parent.parent
fields='was_accepted old_moved old_live old_static short_greedy short_joint old_probes examined sites region_checks visits capped two three greedy_only joint_only'.split()
tot=[]
for z in csv.DictReader((a.snapshots/'states.csv').open()):
    data=(a.snapshots/z['snapshot']).read_bytes()
    assert hashlib.sha256(data).hexdigest()==z['state_sha']
    res=subprocess.check_output([R/'build'/a.program],input=data,timeout=12).split()
    if res==[b'SKIP']:
        tot.append(z|{k:0 for k in fields}|dict(tested=0,witness_over_live=0,witness_over_greedy=0))
        continue
    d=dict(zip(fields,map(int,res),strict=True))
    assert d['old_live']==int(z['old_return'])
    assert int(z['old_moved'])==d['old_moved']
    v=d['short_joint']-max(d['old_live'],d['old_static'])
    g=d['short_joint']-max(d['short_greedy'],d['old_live'])
    tot.append(z|d|dict(tested=1,witness_over_live=max(v,0),witness_over_greedy=max(g,0)))
with a.out.open('w')as f:
    w=csv.DictWriter(f,fieldnames=list(tot[0]),lineterminator='\n');w.writeheader();w.writerows(tot)
now=[r for r in tot if r['tested']]
print('total snapshots',len(tot),'eligible non-direct',len(now))
print('candidates',sum(r['examined']for r in now),'2/3',sum(r['two']for r in now),sum(r['three']for r in now))
for k in ('old_live','old_static','short_greedy','short_joint','witness_over_live','witness_over_greedy','joint_only','greedy_only','capped','region_checks','visits'):
    print(k,sum(r[k]for r in now))
print('gain-sites live and strong greedy',sum(r['witness_over_live']>0 for r in now),sum(r['witness_over_greedy']>0 for r in now))
