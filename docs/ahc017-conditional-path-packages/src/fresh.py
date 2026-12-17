#!/usr/bin/env python3
import argparse,csv,hashlib,subprocess
from pathlib import Path
R=Path(__file__).resolve().parent.parent
p=argparse.ArgumentParser();p.add_argument('out',type=Path);p.add_argument('--count',type=int,default=4)
p.add_argument('--tight',action='store_true')
a=p.parse_args();d=a.out.resolve();d.mkdir(parents=True)
seed=[int.from_bytes(hashlib.sha256(f'AHC017/bundle-geographic/20261217/{d.name}/{i}'.encode()).digest()[:8],'little') for i in range(a.count*(8 if a.tight else 1))]
assert len(set(seed))==len(seed)
(d/'seeds.txt').write_text(''.join(f'{x}\n'for x in seed))
subprocess.run([R/'build/gen',d/'seeds.txt','--dir',d/'in'],check=True)
rows=[]
for i,s in enumerate(seed):
    key=f'{i:04}'
    b=(d/'in'/(key+'.txt')).read_bytes();n,m,k,q=map(int,b.splitlines()[0].split())
    quota=(m+k-1)//k
    rows.append(dict(file=key,seed=s,N=n,M=m,D=k,K=q,slack=q-quota,sha=hashlib.sha256(b).hexdigest()))
wanted=sorted(rows,key=lambda r:((r['K']*r['D']-r['M'])/r['M'],int(r['file'])))[:a.count] if a.tight else rows
for name,table in [('manifest',wanted),('population',rows)]:
    with (d/(name+'.csv')).open('w')as f:
        w=csv.DictWriter(f,fieldnames=list(table[0]),lineterminator='\n');w.writeheader();w.writerows(table)
