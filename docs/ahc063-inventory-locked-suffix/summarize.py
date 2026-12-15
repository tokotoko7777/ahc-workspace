#!/usr/bin/env python3
import argparse,csv,statistics,json
a=argparse.ArgumentParser()
a.add_argument('files',nargs='+');a.add_argument('--control',default='control');x=a.parse_args()
v={}
for p in x.files:
 for r in csv.DictReader(open(p)):
  key=r['seed'];v.setdefault(key,{})[r['arm']]=r
for level in ['all','sparse','medium','dense']:
 keys=[k for k,r in v.items() if level=='all' or ('sparse' if 5*int(next(iter(r.values()))['M'])<2*int(next(iter(r.values()))['N'])**2 else 'medium' if 5*int(next(iter(r.values()))['M'])<3*int(next(iter(r.values()))['N'])**2 else 'dense')==level]
 print(level,len(keys))
 if not keys:continue
 for arm in sorted(next(iter(v.values()))):
  y=[v[k][arm] for k in keys if arm in v[k] and x.control in v[k]]
  old=[int(v[r['seed']][x.control]['cost']) for r in y]
  new=[int(r['cost']) for r in y]
  if not y:continue
  s=lambda key:sum((int(i[key]=='True') if key=='perfect' else int(i[key] or '0')) for i in y)
  dt=[k-l for k,l in zip(old,new)]
  raw=sum(new);pct=100*(sum(old)-raw)/sum(old)
  print(arm, 'cost',raw,'improvement%',round(pct,3),'WTL',(sum(d>0 for d in dt),dt.count(0),sum(d<0 for d in dt)),
  *[f'{k}={s(k)}' for k in ['perfect','errors','missing','rollbacks','crossed','force_correct','replay_probes','replay_kept','rollback_kept']],
  'median_ms',statistics.median(float(r['ms']) for r in y),'max_ms',max(float(r['ms']) for r in y),'worst',min(dt),'best',max(dt))

