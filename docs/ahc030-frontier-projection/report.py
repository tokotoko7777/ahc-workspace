#!/usr/bin/env python3
from collections import defaultdict
from pathlib import Path
import csv,argparse,math,statistics as st,re,json
p=argparse.ArgumentParser()
p.add_argument('csv',nargs='+',type=Path);p.add_argument('--ref',default='old');p.add_argument('--json',type=Path)
a=p.parse_args();output={}
def tag(rows,k,n):
 v=[0]*n
 for r in rows:
  z=re.findall(r'#'+k+r'((?: -?\d+)+)',r['comments'])
  if z:
   vv=list(map(int,z[-1].split()))
   for i,x in enumerate(vv[:n]):v[i]+=x
 return v
for path in a.csv:
 arms=defaultdict(dict)
 for r in csv.DictReader(path.open()):
  name=r['arm'];key=(r['file'],r['rep'])
  assert key not in arms[name]
  arms[name][key]=r
 base=arms[a.ref];group={}
 for name,rows in sorted(arms.items()):
  group[name]={}
  for split,g in {'all':lambda x:True,'Mge4':lambda x:int(x['M'])>=4,'M4to7':lambda x:4<=int(x['M'])<=7,'Mge8':lambda x:int(x['M'])>=8,'Mle3':lambda x:int(x['M'])<=3}.items():
   ids=[k for k in sorted(rows.keys()&base.keys()) if g(base[k])]
   if not ids:continue
   x=[rows[k]for k in ids];y=[base[k]for k in ids]
   assert all(w['input_sha256']==r['input_sha256'] for w,r in zip(x,y))
   abs1=[int(q['score'])for q in x];abs0=[int(q['score'])for q in y];d=[w-r for w,r in zip(abs1,abs0)]
   ratio=[w/r for w,r in zip(abs1,abs0)]
   def sumk(r,k):return sum(int(z[k])for z in r)
   z=dict(n=len(x),now=sum(abs1),old=sum(abs0),d=sum(d),trim=sum(d)-min(0,min(d)),
          worst=max(d),worst_ratio=max(ratio),geo=math.exp(st.mean(map(math.log,ratio))),
          wins=sum(q<0 for q in d),ties=d.count(0),loss=sum(q>0 for q in d),
          cpu=sum(float(q['cpu'])for q in x),oldcpu=sum(float(q['cpu'])for q in y),
          max_time=max(float(q['seconds'])for q in x),drill=sumk(x,'drills'),survey=sumk(x,'surveys'),wrong=sumk(x,'wrong'),
          old_drill=sumk(y,'drills'),old_survey=sumk(y,'surveys'),old_wrong=sumk(y,'wrong'),
          same=sum(w['action_sha256']==r['action_sha256']for w,r in zip(x,y)),
          active=tag(x,'ACTIVE',5),projection=tag(x,'PROJECT',7),compressed=tag(x,'COMPACT',7),bridge=tag(x,'BRIDGE',6),policy=tag(x,'R30',11),front=tag(x,'FRONT',11))
   print(f"{path.parent.name:<15} {name:<16} {split:<7} {z['n']:3} {z['old']/1e6:9.3f} -> {z['now']/1e6:9.3f} trim {z['trim']/1e6:+8.3f} geo {z['geo']:.4f} {z['wins']:2}W{z['ties']:2}T{z['loss']:2}L cpu {z['cpu']:.3f}/{z['oldcpu']:.3f} max {z['max_time']:.3f} D/S/W {z['drill']}/{z['survey']}/{z['wrong']} active{z['active'][2:4]} proj{z['projection'][1:4]} compact{z['compressed'][1:3]} bridge{z['bridge'][0:6]} pol{z['policy'][:10]} front{z['front'][:8]} skip{z['front'][10]}")
   group[name][split]=z
 output[path.parent.name]=group
if a.json:a.json.write_text(json.dumps(output,indent=2)+'\n')
