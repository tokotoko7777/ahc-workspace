#!/usr/bin/env python3
import csv,sys,json,hashlib
from pathlib import Path
inputs=[(Path(sys.argv[1]),40),(Path(sys.argv[2]),24)]
digest='f27f23a0c4dbcedc940a0adc9eaafa7b1be77382199ca47f295dad9cddc9aae7'
assert hashlib.sha256(Path(sys.argv[3]).read_bytes()).hexdigest()==digest
all_d=[];seen=set();gate=True;out=[]
for (f,n) in inputs:
 rows={}
 for a in csv.DictReader(f.open()):
  x=a['seed'],a['arm'];assert x not in rows
  rows[x]=a
 seeds=sorted({s for s,_ in rows})
 assert len(seeds)==n and not seen&set(seeds);seen.update(seeds)
 d=[];rat=[];tm=[];score0=score1=0
 for s in seeds:
  old=rows[s,'extra'];new=rows[s,'routeFast']
  assert old['input_sha256']==new['input_sha256']==rows[s,'candidate']['input_sha256']
  assert all(int(r['steps'])==int(r['X']) and int(r['score'])==int(r['C'])+int(r['Q']) for r in (old,new,rows[s,'candidate']))
  x,y=int(old['score']),int(new['score']);score0+=x;score1+=y
  d.append(y-x);rat.append(y/x)
  tm.append(float(new['seconds']))
 all_d.extend(d)
 a=dict(group=f.parent.name,n=n,old=score0,new=score1,trim=sum(d)-min(0,min(d)),worst=max(d),
        max_ratio=max(rat),max_wall=max(tm),wtl=[sum(v<0 for v in d),d.count(0),sum(v>0 for v in d)])
 good=max(d)<=3 and max(rat)<=1.15 and max(tm)<=1.85 and sum(d)<=0
 if n==40:good=good and a['trim']<0
 a['group_pass']=good;gate=gate and good;out.append(a)
gate=gate and sum(v<0 for v in all_d)>sum(v>0 for v in all_d)
print(json.dumps(dict(pass_gate=gate,groups=out),indent=2))
