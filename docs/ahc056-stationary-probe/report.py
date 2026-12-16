import argparse,csv,json,re
from collections import defaultdict
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('root',type=Path);a=p.parse_args()
d={}
for f in sorted(a.root.glob('*/scores.csv')):
 rows=list(csv.DictReader(f.open()))
 t=defaultdict(dict)
 for z in rows:
  assert int(z['X'])<=int(z['steps'])<=int(z['T'])
  t[z['arm']][z['file']]=z
 o={}
 for arm,rows in t.items():
  n=len(rows);parse=[]
  for z in rows.values():
   m=re.search(r'\bSTAY ((?:\d+ ){19}\d+)',z['diag'])
   if m:parse.append(tuple(map(int,m[1].split())))
  if parse:assert len(parse)==n and all(q[18]==0 for q in parse)
  s=dict(score=sum(int(z['score'])for z in rows.values()),cases=n,
      C=sum(int(z['C'])for z in rows.values()),Q=sum(int(z['Q'])for z in rows.values()),M=sum(int(z['M'])for z in rows.values()),
      extra_outputs=sum(int(z['steps'])!=int(z['X'])for z in rows.values()),
      supersum=sum(int(z['steps'])-int(z['X'])for z in rows.values()),
      max_wall=max(float(z['seconds'])for z in rows.values()),cpu_sum=sum(float(z['cpu'])for z in rows.values()),
      stages=[sum(x)for x in zip(*parse)]if parse else [])
  if 'more' in t and set(rows)==set(t['more']):
   ds=[(int(z['score'])-int(t['more'][i]['score']),z['steps']!=z['X'])for i,z in rows.items()]
   v=[x for x,e in ds]
   w=sum(x<0 for x in v);l=sum(x>0 for x in v)
   s['comparison']=dict(delta=sum(v),win=w,tie=n-w-l,loss=l,max_regression=max(v),
        trim=sum(v)-min(0,min(v)),stop_wins=sum(x<0 and e for x,e in ds))
  o[arm]=s
 d[f.parent.name]=o
if 'fixed' in d:
 cp=a.root/'fixed'
 paths=sorted(cp.glob('*.fixed4.txt'))
 assert len(paths)==8
 for arm in ('fixed4','fixed5','randomS','pressureS','layerS','twoS','shadowS'):
  b=[ [tuple(map(int,l.split()[1:]))for l in (cp/f'{x.name.split(".")[0]}.{arm}.txt').open()if l.startswith('STR ')] for x in paths]
  orig=[[tuple(map(int,l.split()[1:]))for l in x.open()if l.startswith('STR ')]for x in paths]
  z=[(x,y)for p,q in zip(b,orig,strict=True)for x,y in zip(p,q,strict=True)]
  assert len(z)==192
  x=d['fixed'][arm];x.update(fixed_internal_CQ=sum(v[2]for v,c in z),
              fixed_internal_moves=sum(v[5]-v[7]for v,c in z),
              fixed_actual_one=sum(v[6]==1 for v,c in z),fixed_actual_two=sum(v[6]==2 for v,c in z),
              fixed_actual_sharedS=sum(v[6]==2 and v[7]==1 for v,c in z),
              fixed_fewer_move_rules=sum(v[5]-v[7]<c[5]for v,c in z),fixed_beats_noS=sum(v[2]<c[2]for v,c in z))
eligible=[]
for a in ('random','stop','window','double','rescue'):
 if 'probe' in d and a in d['probe']:
  z=d['probe'][a]['comparison']
  if z['delta']<0 and z['trim']<0 and z['stop_wins']>=2:eligible.append(a)
d['eligible_new_refine']=eligible
print(json.dumps(d,ensure_ascii=False,indent=2))
