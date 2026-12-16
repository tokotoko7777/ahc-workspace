#!/usr/bin/env python3
from pathlib import Path
import argparse,csv,subprocess,re
from bench import fields,replay,sha,exact_score
p=argparse.ArgumentParser();p.add_argument('tester',type=Path);p.add_argument('data',type=Path)
p.add_argument('bin',type=Path);p.add_argument('base_csv',type=Path)
p.add_argument('result',type=Path);p.add_argument('--arm',default='window');p.add_argument('--slice',type=int,default=24)
p.add_argument('--cpu',type=int,default=3)
o=p.parse_args()
bases={r['file']:r for r in csv.DictReader(o.base_csv.open()) if r['arm']==o.arm}
rows=[]
for file,z in list(sorted(bases.items()))[:o.slice]:
 src=(o.data/'in'/f'{file}.txt').read_bytes()
 assert sha(src)==z['input_sha256']
 n,d,q,w=fields(src)
 r=subprocess.run(['taskset','-c',str(o.cpu),o.tester.resolve(),o.bin.resolve()],input=src,capture_output=True,check=True,timeout=2)
 x=replay(src,r.stdout)
 v=re.search(rb'Score = (\d+)',r.stderr)
 assert v and int(v[1])==x['absolute']
 normal=b'\n'.join(l for l in r.stdout.splitlines() if not l.startswith(b'#'))+b'\n'
 assert sha(normal)==z['normal_sha'],file
 def W(x):return sum(v for a,v in enumerate(w) if x>>a&1)
 for j,t in enumerate(r.stdout.splitlines()):
  if not t.startswith(b'#w '):continue
  p,k,*s=map(int,t.split()[1:])
  ints=[a|(b<<64) for a,b in zip(s[::2],s[1::2],strict=True)]
  h,l,u,a,b,*ss=ints
  assert (h|l|u).bit_count()==h.bit_count()+l.bit_count()+u.bit_count() and h and l and u.bit_count()==k
  assert all(f&u==f for f in [a,b,*ss])
  score=lambda f: (W(h)+W(f))**2+(W(l)+W(u^f))**2
  c,e=score(a),score(b)
  assert e<=c,(file,j,c,e)
  subsets=[0]
  for bit in range(n):
   if u>>bit&1:subsets += [x|(1<<bit) for x in subsets]
  rows.append(dict(file=file,start=p,width=k,n=d,base=c,selected=e,shortbest=min(map(score,ss)),
                   best=min(map(score,subsets)),different=int(a!=b)))
with o.result.open('w') as f:
 x=csv.DictWriter(f,fieldnames=list(rows[0]),lineterminator='\n');x.writeheader();x.writerows(rows)
print('windows',len(rows),'changed',sum(r['different'] for r in rows),'wins',sum(r['selected']<r['base'] for r in rows),
      'tested exact short optimum',sum(r['selected']==r['shortbest'] for r in rows),'best in full',sum(r['selected']==r['best'] for r in rows))
