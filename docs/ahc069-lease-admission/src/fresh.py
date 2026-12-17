#!/usr/bin/env python3
import argparse,csv,hashlib,subprocess
from pathlib import Path
R=Path(__file__).resolve().parent.parent
p=argparse.ArgumentParser();p.add_argument('out',type=Path)
p.add_argument('--count',type=int,default=5);p.add_argument('--stress',action='store_true')
a=p.parse_args();d=a.out.resolve();d.mkdir(parents=True)
n=a.count*(5 if a.stress else 1)
s=[int.from_bytes(hashlib.sha256(f'AHC069/deferred-geometry/20261217/{d.name}/{i}'.encode()).digest()[:8],'little') for i in range(n)]
assert len(set(s))==n and not any(6954300000<=z<=6954500000 for z in s)
(d/'seeds.txt').write_text(''.join(f'{z}\n' for z in s))
g=subprocess.check_output([R/'build/gen',d/'seeds.txt','--verbose','--dir',d/'in'],text=True)
all_rows=[]
for r in csv.DictReader(g.splitlines()):
    q=d/'in'/(r['file']+'.txt');b=q.read_bytes();t=b.splitlines()
    N,M,price=t[0].decode().split();assert (int(N),int(M))==(50,1000)
    all_rows.append(r|dict(R=price,ponds=sum(z.count(b'#')for z in t[1:51]),sha=hashlib.sha256(b).hexdigest()))
assert [int(r['seed'])for r in all_rows]==s
if a.stress:
    # Prespecified public low-capacity terrain; do not read any private arrival
    # data or outputs to select cases. Prefer R <= 0.06 when available.
    chosen=sorted(all_rows,key=lambda r:(float(r['R'])>.060,-r['ponds'],int(r['file'])))[:a.count]
else:chosen=all_rows
for name,rr in [('manifest',chosen),('population',all_rows)]:
    with (d/(name+'.csv')).open('w') as f:
        w=csv.DictWriter(f,fieldnames=list(rr[0]),lineterminator='\n');w.writeheader();w.writerows(rr)
