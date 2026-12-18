#!/usr/bin/env python3
# Same input, same final memberships and query responses on every arm.
# Fake no inputs: actual old questions only; reconstructed oracle is exact.
import argparse,gzip,json,subprocess,re,hashlib
from pathlib import Path
from compare_locked import mst,weights,connect
from matching_tape import tape

def main():
 p=argparse.ArgumentParser()
 for n in ['root','trial','out']:p.add_argument(n,type=Path)
 a=p.parse_args();r=a.root
 j=json.loads((r/'dev/original.json').read_text())
 chosen=set((r/'stage/COVER_CASES.txt').read_text().split())
 out=[]
 for v in j:
  if v['split']+':'+v['file'] not in chosen:continue
  u=v['split']+'-'+v['file']
  f=a.trial/(u+'-base.out.gz')
  assert f.is_file()
  raw=(r/'dev'/v['split']/'in'/(v['file']+'.txt')).read_bytes()
  assert hashlib.sha256(raw).hexdigest()==v['sha256']
  n,m,Q,L,W=map(int,raw.splitlines()[0].split());sz,d=weights(raw)
  q,g,t=tape(sz,gzip.decompress(f.read_bytes()))
  public_lines=raw.splitlines()[2:2+n]
  tok=[f'{n} {m} {L} {W}'.encode(),raw.splitlines()[1],*public_lines,str(len(q)).encode()]
  line=lambda g:' '.join(map(str,g)).encode()
  for z in q:
   tok.append(line([len(z),*z]))
   for e in mst(z,d):tok.append(line(e))
  for c in g:tok.append(line(c))
  payload=b'\n'.join(tok)+b'\n'
  sc=lambda forest:sum(d(x,y) for T in forest for x,y in T)
  before=sc(t)
  z=dict(name=u,score=before,query_count=len(q),ideal=sum(d(*e) for G in g for e in mst(G,d)),arms={})
  arms=[('full',r/'axis_replay1','0'),('candidate',r/'axis_replay1','1'),('seed_shadow',r/'axis_replay2','1')]
  if len(out)%2:arms.reverse()
  for name,binary,mode in arms:
   run=subprocess.run([binary,mode,'165'],input=payload,capture_output=True,timeout=4,check=True)
   f=iter(run.stdout.splitlines());samples,ncompar,fit_us=map(int,next(f).split());x=[]
   for G,T in zip(g,t):
    k,*rest=map(int,next(f).split())
    if len(G)<=L:assert k==0 and not rest;x.append(T);continue
    E=list(zip(rest[::2],rest[1::2],strict=True))
    assert len(E)==k==len(G)-1
    assert len(set(connect(G,E).values()))==1
    x.append(E)
   assert next(f,None) is None
   log=re.search(rb'^AXISFIT (.+)$',run.stderr,re.M)
   z['arms'][name]=dict(score=sc(x),fit_us=fit_us,samples=samples,comparisons=ncompar,
       axis_log=list(map(int,log[1].split())) if log else None)
  print(u,z['score'],z['ideal'],*(z['arms'][a]['score'] for a in ('full','candidate','seed_shadow')),flush=True)
  out.append(z)
 a.out.write_text(json.dumps(out,indent=2)+'\n')
 print('TOTALS',len(out),sum(z['score'] for z in out),{a:sum(z['arms'][a]['score'] for z in out) for a in out[0]['arms']})
if __name__=='__main__':main()

