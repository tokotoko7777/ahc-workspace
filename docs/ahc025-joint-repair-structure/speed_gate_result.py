#!/usr/bin/env python3
import sys,csv,json,statistics
from pathlib import Path
p=Path(sys.argv[1])
s={}
exact=True
for n,N in [('speed-focus',144),('speed-natural',120),('speed-high',24)]:
 by={}
 for x in csv.DictReader((p/(n+'.csv')).open()):
  y=by.setdefault(x['arm'],{})
  k=(x['file'],x['rep']);assert k not in y;y[k]=x
 a,b=by['incumbent'],by['candidate'];assert a.keys()==b.keys() and len(a)==N
 assert all(a[k]['input_sha256']==b[k]['input_sha256'] for k in a)
 t0=sum(float(x['cpu']) for x in a.values());t1=sum(float(x['cpu'])for x in b.values())
 identical=sum(a[k]['normal_sha']==b[k]['normal_sha'] and a[k]['absolute']==b[k]['absolute']for k in a)
 ma=max(float(x['seconds']) for x in b.values())
 z=dict(n=N,identical=identical,cpu_old=t0,cpu_new=t1,delta_percent=100*(t1/t0-1),
        median_ratio=statistics.median(float(b[k]['cpu'])/float(a[k]['cpu'])for k in a),max_s=ma)
 exact&=identical==N and ma<1.85
 s[n]=z
g=s['speed-focus'];eligible=exact and g['delta_percent']<=-2.5 and g['median_ratio']<1
print(json.dumps(dict(speed_only=True,eligible=eligible,equality=exact,cohorts=s),indent=2))
