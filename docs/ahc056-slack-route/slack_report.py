import argparse,csv,re,statistics
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('runs',type=Path,nargs='+');p.add_argument('--json',action='store_true');a=p.parse_args()
from collections import defaultdict
import json
full={}
for path in a.runs:
 rows=list(csv.DictReader(path.open()))
 table=defaultdict(dict)
 for x in rows:
  assert float(x['seconds'])>0 and int(x['X'])<=int(x['steps'])<=int(x['T'])
  table[x['arm']][x['file']]=x
 f={};groups=path.parent.name
 for k,u in table.items():
  re0=[];fixed=[];rescue=[]
  for x in u.values():
   if k in ('base','more','shadow','fixedshort','fixedMore','fixedShort','fixedShadow','pricedShort'):assert x['steps']==x['X']
   for s,bag in [('SLACK',re0),('FIXSLACK',fixed),('RESCUE',rescue)]:
    m=re.search(r'\b'+s+r' ((?:\d+ ){0,35}\d+)(?!\d)',x['diag'])
    if m:bag.append(list(map(int,m[1].split())))
  if re0:assert len(re0)==len(u) and all(x[11]==0 for x in re0)
  if fixed:assert len(fixed)==len(u)
  if rescue:assert len(rescue)==len(u)
  sumcol=lambda z:[sum(x)for x in zip(*z)]if z else []
  extra=[int(x['steps'])-int(x['X'])for x in u.values()]
  cases={h:int(x['score'])for h,x in u.items()}
  x=dict(count=len(u),score=sum(cases.values()),C=sum(int(x['C'])for x in u.values()),
   Q=sum(int(x['Q'])for x in u.values()),M=sum(int(x['M'])for x in u.values()),
   cpu=sum(float(x['cpu'])for x in u.values()),wall_max=max(float(x['seconds'])for x in u.values()),
   used_extra=sum(v>0 for v in extra),extra_sum=sum(extra),extra_max=max(extra),slack=sumcol(re0),fixed=sumcol(fixed),rescue=sumcol(rescue))
  x['pair']={}
  for h in ('base','more','layer','mix','fixedMore','pricedShort','rescueRandom'):
   if h==k or h not in table or set(u)!=set(table[h]):continue
   d=[(int(c['score'])-int(table[h][i]['score']),int(c['steps'])>int(c['X']))for i,c in u.items()]
   vv=[v for v,_ in d];ww=sum(v<0 for v in vv);ll=sum(v>0 for v in vv)
   x['pair'][h]=dict(delta=sum(vv),wins=ww,ties=len(vv)-ww-ll,losses=ll,max_regression=max(vv),
    trim=sum(vv)-min(0,min(vv)),extra_wins=sum(v<0 and zz for v,zz in d),extra_losses=sum(v>0 and zz for v,zz in d))
  f[k]=x
 full[groups]=f
if a.json:
 print(json.dumps(full,ensure_ascii=False,indent=2))
else:
 for g,f in full.items():
  print('\n'+g)
  for k,v in f.items():
   print(k,{z:v[z] for z in ('count','score','C','Q','M','cpu','wall_max','used_extra','extra_sum','extra_max')})
   for field in ('slack','fixed','rescue'):
    if v[field]:print(' ',field,v[field])
   for h,row in v['pair'].items():print(' ',h,row)
