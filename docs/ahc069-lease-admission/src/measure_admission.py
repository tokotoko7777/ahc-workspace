#!/usr/bin/env python3
import argparse,csv,hashlib,subprocess,collections,json
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('snapshots',type=Path);p.add_argument('out',type=Path)
a=p.parse_args();R=Path(__file__).resolve().parent.parent
H=lambda b:hashlib.sha256(b).hexdigest()
rows=[];skip=0
for r in csv.DictReader((a.snapshots/'states.csv').open()):
    f=a.snapshots/r['snapshot'];present=f.read_bytes();assert H(present)==r['state_sha']
    # Leave the actual next arrivals unread until the current decisions are fixed.
    pred=subprocess.check_output([R/'build/admission-probe'],input=present,timeout=12)
    if pred==b'SKIP\n':
        skip+=1;continue
    fee,free,density,*g=pred.split();assert len(g)==10
    picks=[int(n) for n in g[1::2]]
    assert len(picks)==5 and all(t in (0,1)for t in picks)
    future=f.with_suffix('.future').read_bytes()
    z=subprocess.check_output([R/'build/admission-probe','evaluate'],input=present+future,timeout=12)
    vv=[tuple(map(int,w.split()))for w in z.splitlines()]
    assert len(vv)==2 and vv[0][0]==0 and vv[1][0]==int(fee)
    for arm,k in enumerate(('stock','six-release','event-release','all-history','premium-history')):
        act=picks[arm]
        v=dict(zip(('current_fee','receipts32','receipts96','accepted32','accepted96'),vv[act],strict=True))
        rows.append(r|dict(method=k,action=act,threshold=float(g[2*arm]),density=float(density),
                           current_placement_fee=int(fee),free=int(free),pred_sha=H(pred),future_sha=H(future))|v)
assert rows
with a.out.open('w')as f:
    w=csv.DictWriter(f,fieldnames=list(rows[0]),lineterminator='\n');w.writeheader();w.writerows(rows)
x=collections.defaultdict(dict)
for r in rows:x[r['snapshot']][r['method']]=r
cnt=collections.Counter()
for v in x.values():
    for n,r in v.items():cnt[n]+=r['action']
q={}
for cand,controls in [('event-release',['stock','six-release']),('six-release',['stock']),('premium-history',['stock','all-history']),
                      ('all-history',['stock'])]:
    for control in controls:
        for k in (32,96):
            cl=collections.Counter();delta=[]
            for v in x.values():
                b,c=v[control],v[cand];score='receipts'+str(k)
                d=c['current_fee']+c[score]-b['current_fee']-b[score]
                delta.append((d,c['snapshot']));cl[c['seed']]+=d
            positive=max(0,max(cl.values()))
            total=sum(cl.values())
            q[f'{cand} vs {control} horizon{k}']={'total':total,'max-cluster-excluded':total-positive,
                'W_T_L':[sum((d>0,d==0,d<0)[i]for d,_ in delta)for i in range(3)],'by_case':dict(cl),
                'worst':min(delta),'best':max(delta)}
summary=dict(snapshots=len(x),skipped_no_site=skip,accepts=dict(cnt),comparators=q)
a.out.with_suffix('.json').write_text(json.dumps(summary,indent=2)+'\n')
print('eligible/skipped',len(x),skip,'accept',dict(cnt))
for a,b in q.items():print(a,b['total'],'cluster excluded',b['max-cluster-excluded'],b['W_T_L'],b['worst'],b['best'])
