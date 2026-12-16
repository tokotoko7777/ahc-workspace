#!/usr/bin/env python3
import csv,re,sys,math
from pathlib import Path
from collections import Counter,defaultdict
from benchmark import Judge
numeric=lambda r,key:float(r[key])
tags=lambda r,k:[list(map(int,m.split())) for m in re.findall(r'#'+k+r'((?: -?\d+)+)',r['comments'])]
for p in map(Path,sys.argv[1:]):
 cohort=p.parent.name if p.name=='scores.csv' else p.stem
 inp=cohort.removeprefix('join-').removeprefix('tape-')
 print(cohort)
 a=defaultdict(dict)
 for r in csv.DictReader(p.open()):
  assert r['file'] not in a[r['arm']] and r['solved']=='1'
  a[r['arm']][r['file']]=r
 for name,rows in a.items():
  u=list(rows.values())
  seg=[z for r in u if (z:=tags(r,'STOPS'))]
  k=[sum(z[-1][x]for z in seg)for x in range(10)]
  detail=[z for r in u for z in tags(r,'STP')]
  acts=Counter((z[3],z[4])for z in detail)
  x=[sum(z[i] for z in detail) for i in range(5,14)]
  jp=[z for r in u if (z:=tags(r,'JOINSTOPS'))]
  jdiag=[sum(z[-1][x]for z in jp)for x in range(9)]
  js=[v for r in u for v in tags(r,'JOINSTOP')]
  jd=[round(sum(z[i]for z in js)/1e6,6)for i in range(3,9)]
  print(name,len(u),sum(int(r['score'])for r in u)/1e6,
        'max',max(numeric(r,'seconds')for r in u),'cpu',round(sum(numeric(r,'cpu')for r in u),4),
        'wrong',sum(int(r['wrong'])for r in u),'diag',k,len(seg),dict(acts),'diag-sums', [round(z/1e6,4)for z in x], 'join',jdiag,'join-sums',jd)
  for base in ('strong','heavy','shadow','joinShadow'):
   if base not in a or base==name:continue
   for label,sel in (('all',lambda r:True),('Mge8',lambda r:int(r['M'])>=8)):
    z=[(r,a[base][i])for i,r in rows.items()if sel(r) and i in a[base]]
    if not z:continue
    assert all(x['input_sha256']==y['input_sha256']for x,y in z)
    d=[int(x['score'])-int(y['score'])for x,y in z]
    rt=[int(x['score'])/int(y['score'])for x,y in z]
    print('  vs',base,label,len(z),'d',round(sum(d)/1e6,4),'trim',round((sum(d)-min(0,min(d)))/1e6,4),
          'geo',round(math.exp(sum(map(math.log,rt))/len(rt)),5),
          'wtl',(sum(x<0 for x in d),d.count(0),sum(x>0 for x in d)),
          'worst',round(max(d)/1e6,4),'same',sum(x['action_sha256']==y['action_sha256']for x,y in z),
          'D/S/W',tuple(sum(int(x[k])-int(y[k])for x,y in z) for k in ['drills','surveys','wrong']))
  cross=p.parent/'raw'
  eligible_dir=Path('dev')/inp/'in'
  if seg and cross.is_dir() and eligible_dir.is_dir():
   empirical=Counter()
   for case,r in rows.items():
    trace=cross/f"{case}.{name}.0.out"
    j=Judge((eligible_dir/f'{case}.txt').read_bytes())
    pending=None
    for line in trace.read_bytes().splitlines():
     if line.startswith(b'#STP '):
      t=list(map(int,line.split()[1:]));assert t[0]==j.step and pending is None
      pending=t
     op=j.operate(line)
     if op is not None and pending is not None:
      c=line.split()[0]; typ=0 if c==b'a' else 1 if line.split()[1]==b'1' else 2
      assert (pending[3] if name=='shadow' else pending[4])==typ
      empirical['queries' if typ>0 else 'guess']+=1
      if typ==0:empirical['correct' if op else 'wrong']+=1
      pending=None
   print('  empirical at differing states',dict(empirical))
