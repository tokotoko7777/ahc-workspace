#!/usr/bin/env python3
"""Development-only hindsight upper bound on fixing independent bag pairs from one query each."""
from pathlib import Path
import argparse,csv,json,re,subprocess
from bench import fields,loads,exact_score,replay,sha,parse_query
p=argparse.ArgumentParser()
p.add_argument('tester',type=Path);p.add_argument('cohort',type=Path);p.add_argument('out',type=Path)
p.add_argument('arms',nargs='+')
a=p.parse_args();arms=dict((x.split('=',1)[0],Path(x.split('=',1)[1]).resolve())for x in a.arms)
manifest=json.loads((a.cohort/'manifest.json').read_text())
def matching(d,edge):
  f=[0]*(1<<d)
  for mask in range(1,1<<d):
    ai=mask&-mask;z=ai.bit_length()-1;rest=mask^ai
    t=rest;v=f[rest]
    while t:
      cj=t&-t;ws=cj.bit_length()-1;t^=cj
      v=max(v,edge[z][ws]+f[rest^cj])
    f[mask]=v
  return f[-1]
rows=[]
for idx,z in enumerate(manifest[::2][:32]):
 src=(a.cohort/'in'/(z['file']+'.txt')).read_bytes();assert sha(src)==z['input_sha256']
 n,d,q,w=fields(src);assert d<=7
 for arm,path in arms.items():
  r=subprocess.run([a.tester.resolve(),path],input=src,capture_output=True,timeout=3,check=True)
  abs_final=replay(src,r.stdout)['absolute'];assert re.search(rb'Score = (\d+)',r.stderr)[1]==str(abs_final).encode()
  network=[(1<<i) for i in range(n)]
  labels=None;spent=0
  for line in r.stdout.splitlines():
   if line.startswith(b'#initial '):
    labels=list(map(int,line.split()[1:]));break
   if line.startswith(b'#'):continue
   parse_query(line,n,w);spent+=1
   l,m,*ids=map(int,line.split())
   if l!=1 or m!=1:continue
   x,y=ids
   if w[x]>=w[y]:network[x]|=1<<y
   if w[x]<=w[y]:network[y]|=1<<x
  assert labels is not None and set(labels)==set(range(d))
  for j in range(n):
   for i in range(n):
    if network[i]>>j&1:network[i]|=network[j]
  assert all(w[i]>=w[j] for i in range(n)for j in range(n)if network[i]>>j&1)
  v=loads(labels,w,d);bag=[[i for i,g in enumerate(labels)if g==j] for j in range(d)]
  exact=[[0]*d for _ in range(d)];order=[[0]*d for _ in range(d)]
  for x in range(d):
   for y in range(x+1,d):
    def check(u,t,known):
      before=v[x]-v[y]
      gain=2*(u-t)*(before-(u-t))
      exact[x][y]=max(exact[x][y],gain)
      if known:order[x][y]=max(order[x][y],gain)
    if len(bag[x])>1:
      for i in bag[x]:check(w[i],0,True)
    if len(bag[y])>1:
      for j in bag[y]:check(0,w[j],True)
    for i in bag[x]:
      for j in bag[y]:check(w[i],w[j],bool((network[i]>>j&1)or(network[j]>>i&1)))
  sq=sum(x*x for x in v)
  ub=matching(d,exact);b=matching(d,order)
  assert 0<=b<=ub<=sq
  model=re.search(rb'J25REC ([^\n]+)',r.stderr)
  rows.append(dict(file=z['file'],seed=z['seed'],N=n,D=d,Q=q,arm=arm,questions_before_start=spent,
     initial=exact_score(v),initial_squared=sq,first_move_oracle=ub,one_question_per_pair_oracle=b,final=abs_final,
     model=(model[1].decode()if model else '')))
with a.out.open('w') as f:
 out=csv.DictWriter(f,fieldnames=list(rows[0]),lineterminator='\n');out.writeheader();out.writerows(rows)
print(len(rows),'development-only hindsight rows')
