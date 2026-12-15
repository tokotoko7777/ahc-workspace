#!/usr/bin/env python3
from pathlib import Path
from bench import official,replay,sha,independent_live
import argparse,csv,re,statistics
p=argparse.ArgumentParser()
for n in ('tools','inputs','meta','out'):p.add_argument(n,type=Path)
p.add_argument('arms',nargs='+')
p.add_argument('--start',type=int,default=0);p.add_argument('--stop',type=int,default=10**9)
p.add_argument('--strict',action='store_true')
p.add_argument('--diagnostics',action='store_true')
a=p.parse_args();t=a.tools.resolve()
b={k:Path(v).resolve() for k,v in (q.split('=',1) for q in a.arms)}
rows=list(csv.DictReader(a.meta.open()))
fields='file seed N D Q arm score seconds output_sha256 input_sha256 strict_seconds initial start_sha rank_sha balance dummy moves strict_moves metrics'.split()
with a.out.open('w') as f:
 w=csv.DictWriter(f,fieldnames=fields,lineterminator='\n');w.writeheader()
 for i in range(a.start,min(a.stop,len(rows))):
  x=rows[i];name=x['file'].removesuffix('.txt')
  data=(a.inputs/(name+'.txt')).read_bytes()
  assert data.splitlines()[0].decode().split()==[x[k] for k in ('N','D','Q')]
  order=list(b);start=[]
  for k in order[i%len(order):]+order[:i%len(order)]:
   out,err,dt=official(t,b[k],data)
   diag=None; metrics=''
   if a.diagnostics:
    pattern=rb'CERT ([0-9 ]+)\n'
    g=re.search(pattern,err);assert g
    from bench import STATS
    v=list(map(int,g[1].split()))
    diag=dict(zip(STATS,v[:len(STATS)],strict=True))
    metrics=' '.join(map(str,v))
    err=err[:g.start()]+err[g.end():]
    h0=re.search(rb'CHAIN ([0-9 ]+)\n',err)
    if h0:
     metrics+=' | '+h0[1].decode();err=err[:h0.start()]+err[h0.end():]
   parsed=replay(data,out,diag)
   h=re.fullmatch(rb'Score = (\d+)\s*',err)
   assert h and int(h[1])==parsed['absolute']
   strict=''
   if a.strict:
    y,strict=independent_live(b[k],data)
    assert y==out and replay(data,y)['absolute']==parsed['absolute']
    strict=f'{strict:.6f}'
   w.writerow(dict(file=name,seed=x['seed'],**{j:x[j] for j in ('N','D','Q')},arm=k,score=parsed['absolute'],
     seconds=f'{dt:.6f}',output_sha256=sha(out),input_sha256=sha(data),strict_seconds=strict,
     initial=parsed['initial'],start_sha=parsed['start_sha256'],rank_sha=parsed['ordering_sha256'],
     balance=(diag or {}).get('balance_queries',''),dummy=(diag or {}).get('dummy',''),
     moves=parsed['moves'],strict_moves=parsed['strict_moves'],metrics=metrics));f.flush()
   start.append((parsed['start_sha256'],parsed['ordering_sha256']))
  if a.diagnostics:assert len(set(start))==1
  if i%20==0:print(i,name,flush=True)
