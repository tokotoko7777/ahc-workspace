#!/usr/bin/env python3
"""Alternating fixed inputs; official tester, independent exact scores, optional independent live."""
import argparse,csv,hashlib,re,time
from pathlib import Path
from bench import official,replay,independent_live
p=argparse.ArgumentParser()
for k in ('tools','input','meta','csv'):p.add_argument(k,type=Path)
p.add_argument('arms',nargs='+')
p.add_argument('--strict',action='store_true')
p.add_argument('--start',type=int,default=0);p.add_argument('--end',type=int)
p.add_argument('--resume',action='store_true')
a=p.parse_args()
R=list(csv.DictReader(a.meta.open()))[a.start:a.end]
arms={k:Path(v).resolve() for k,v in (z.split('=',1) for z in a.arms)}
def sha(w):return hashlib.sha256(w).hexdigest()
fields=list(R[0])+['arm','score','sec','strict_sec','output_sha256','metrics']
started=0
if a.resume and a.csv.exists():
 with a.csv.open() as f:
  r=csv.DictReader(f);assert r.fieldnames==fields, (r.fieldnames,fields)
  old=list(r)
 k=len(arms)
 while (started+1)*k<=len(old):
  C=old[k*started:k*(started+1)]
  assert {x['arm'] for x in C}==set(arms) and {x['file'] for x in C}=={R[started]['file']}
  started+=1
 if started*k!=len(old):
  with a.csv.open('w') as f:
   w=csv.DictWriter(f,fieldnames=fields,lineterminator='\n');w.writeheader();w.writerows(old[:started*k])
with a.csv.open('a' if started else 'w') as f:
 w=csv.DictWriter(f,fieldnames=fields,lineterminator='\n')
 if not started:w.writeheader()
 for x,s in enumerate(R[started:],a.start+started):
  data=(a.input/(s['file']+'.txt')).read_bytes()
  assert sha(data)==s['input_sha256']
  exp=list(arms)
  k=x%len(exp);exp=exp[k:]+exp[:k]
  if (x//len(exp))%2:exp.reverse()
  for k in exp:
   output,err,sec=official(a.tools.resolve(),arms[k],data)
   m=re.search(rb'(?m)^Score = (\d+)',err);assert m,(k,s,err)
   exact=replay(data,output)['absolute']
   assert int(m[1])==exact
   t=''
   if a.strict:
    ret,ss=independent_live(arms[k],data)
    assert ret==output,(k,s,'independent exact dialogue')
    t=f'{ss:.7f}'
   meta=' '.join(re.findall(rb'(?m)^H25 ([^\n]+)',err)[i].decode() for i in range(len(re.findall(rb'(?m)^H25 ([^\n]+)',err))))
   w.writerow(dict(s,arm=k,score=exact,sec=f'{sec:.7f}',strict_sec=t,output_sha256=sha(output),metrics=meta))
  f.flush()
  if (x-a.start)%8==0 or (a.start+len(R)==x+1):print(a.meta.stem,x+1,a.start+len(R),flush=True)
