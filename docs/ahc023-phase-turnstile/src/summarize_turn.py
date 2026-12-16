#!/usr/bin/env python3
import csv,json,re,collections,hashlib,math,statistics
from pathlib import Path
p=Path(__file__).resolve().parent.parent
out={}
for name in ('dev1','dev2','dev3'):
 f=p/'results'/(name+'.csv')
 if not f.is_file() or not f.stat().st_size:continue
 tabs=collections.defaultdict(dict)
 for x in csv.DictReader(f.open()):tabs[x['arm']][x['file']]=x
 ids=sorted(set.intersection(*(set(t) for t in tabs.values())))
 if not ids:continue
 def measure(a,ref,ids):
  m=collections.Counter()
  for i in ids:m.update({k:int(v) for k,v in re.findall(r'(\w+)=(-?\d+)',a[i]['metrics'])})
  b=[(i,int(a[i]['score']),int(ref[i]['score'])) for i in ids]
  diff=[j-k for i,j,k in b]
  worst=min(b,key=lambda z:z[1]/z[2])
  return dict(n=len(ids),score=sum(j for i,j,k in b),ref=sum(k for i,j,k in b),delta=sum(diff),
              WTL=[sum(v>0 for v in diff),sum(v==0 for v in diff),sum(v<0 for v in diff)],drop_max=sum(diff)-max(diff+[0]),
              max_wall=max(float(a[i]['wall_s']) for i in ids),cpu=sum(float(a[i]['cpu_s']) for i in ids),
              worst=[worst[0],worst[1],worst[2],100*(worst[1]/worst[2]-1)],
              geometric=math.exp(statistics.mean(math.log(j/k) for i,j,k in b)),counters=dict(m))
 arms={}
 for key,c in tabs.items():
  variants={r:measure(c,x,ids) for r,x in tabs.items() if r!=key}
  ref=tabs['graph-lazy'];v=measure(c,ref,ids)
  v['by_d']={d:{k:x for k,x in measure(c,ref,[i for i in ids if int(ref[i]['d'])==d]).items() if k!='counters'}
              for d in sorted({int(ref[i]['d']) for i in ids})}
  v['comparators']={r:{k:x for k,x in m.items() if k!='counters'} for r,m in variants.items()}
  arms[key]=v
 out[name]=dict(inputs=len(ids),outputs=sum(len(t) for t in tabs.values()),file_sha=hashlib.sha256(f.read_bytes()).hexdigest(),arms=arms)
 print(name,len(ids),[(k,v['score'],v['delta'],v['WTL'],v['drop_max'],round(v['max_wall'],6)) for k,v in arms.items()])
q=p/'results'/'master.json';q.write_text(json.dumps(out,indent=2)+'\n')
