#!/usr/bin/env python3
import csv,hashlib,random
from pathlib import Path
D=Path('newdev/synthetic');(D/'in').mkdir(parents=True);(D/'plans').mkdir()
rows=[]
for gform in ('straight','turn','narrow','chicane'):
    n=20;s=n//2
    shape={'straight':[(7,10)],'turn':[(5,10),(5,16)],'narrow':[(13,10)],
           'chicane':[(3,10),(3,4),(8,4),(8,14),(14,14),(14,12)]}[gform]
    p=s;protected={p}
    for ty,tx in shape:
        y,x=divmod(p,n);t=ty*n+tx
        while p!=t:
            z,w=divmod(p,n)
            p+=((1 if ty>z else -1)*n) if z!=ty else (1 if tx>w else -1)
            protected.add(p)
    gy,gx=shape[-1]
    initial=[gform!='narrow' or j in protected for j in range(n*n)]
    initial[-1]=False
    mask=''.join(str(int(v in protected)) for v in range(n*n))
    for trial in range({'straight':8,'turn':8,'narrow':4,'chicane':6}[gform]):
        seed=102021+trial
        order=list(range(n*n));order.remove(s);random.Random(seed).shuffle(order)
        v=f'{len(rows):04d}'
        inp=(f'{n} {gy} {gx}\n'+''.join(''.join('.' if initial[r*n+c] else 'T' for c in range(n))+'\n' for r in range(n))+
             ''.join(f'{u//n} {u%n}\n' for u in order)).encode()
        (D/'in'/(v+'.txt')).write_bytes(inp);(D/'plans'/(v+'.plan')).write_text(mask+'\n')
        rows.append(dict(split='synthetic',idx=v,seed=seed,N=n,K=initial.count(False),gy=gy,gx=gx,input_sha=hashlib.sha256(inp).hexdigest(),layer=gform))
with(D/'meta.csv').open('w') as f:
 w=csv.DictWriter(f,fieldnames=rows[0],lineterminator='\n');w.writeheader();w.writerows(rows)
