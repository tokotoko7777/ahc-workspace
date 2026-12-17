#!/usr/bin/env python3
import argparse,csv,hashlib,subprocess
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('snapshots',type=Path);p.add_argument('out',type=Path)
a=p.parse_args()
R=Path(__file__).resolve().parent.parent
H=lambda b:hashlib.sha256(b).hexdigest()
rows=[]
def cells(z):
    mode,x,y,w,h,d,top,right,l=map(int,z.split())
    j=x if top else x+h-1
    g=[]
    for i in range(x,x+h):
        for k in range(y+(w-d if i==j and right else 0),y+(w if i!=j or right else d)):
            g.append((k,i) if mode else (i,k))
    return sorted(g)
for r in csv.DictReader((a.snapshots/'states.csv').open()):
    f=a.snapshots/r['snapshot'];public=f.read_bytes();assert H(public)==r['state_sha']
    # This process receives no future information: actual choices are materialized
    # before opening any of the future commands used by the offline evaluator.
    fresh=subprocess.check_output([R/'build/site-temporal'],input=public,timeout=8)
    meta,*sit=fresh.splitlines();name,num,L=meta.split();assert name==b'INFO' and len(sit)==3
    coords=[cells(z)for z in sit]
    assert len({len(c)for c in coords})==1 and all(len(c)==len(set(c))for c in coords)
    private=f.with_suffix('.future').read_bytes()
    msg=public+b'\n'.join(sit)+b'\n'+private
    pred=subprocess.check_output([R/'build/site-temporal','evaluate'],input=msg,timeout=8)
    r0=list(map(lambda z:tuple(map(int,z.split())),pred.splitlines()));assert len(r0)==3 and len({r[0]for r in r0})==1
    for m,k in enumerate(('old3','exact-anchor','exact-coverage')):
        v=dict(zip(('current_fee','future8','future24','count8','count24'),r0[m],strict=True))
        rows.append(r|dict(method=k,options=int(num),length=int(L),changes=int(coords[m]!=coords[0]),future_sha=H(private),
                        candidate=sit[m].decode(),choice_sha=H(fresh))|v)
with a.out.open('w')as f:
    w=csv.DictWriter(f,fieldnames=list(rows[0]),lineterminator='\n');w.writeheader();w.writerows(rows)
for m in ('old3','exact-anchor','exact-coverage'):
    rr=[r for r in rows if r['method']==m]
    print(m,len(rr),{k:sum(r[k]for r in rr)for k in ('current_fee','future8','future24','count8','count24','changes')})
