#!/usr/bin/env python3
"""Fresh official cases, predetermined by cohort key; never use hidden outcomes for filtering."""
import argparse,csv,hashlib,subprocess
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument('gen',type=Path);p.add_argument('official_seed',type=Path)
p.add_argument('out',type=Path);p.add_argument('split',choices=['dev','pilot','hold','extra','stress','work'])
a=p.parse_args()
official=set(map(int,a.official_seed.read_text().split()))
shape={
 'dev':[(0,0,s*s) for s in (2,4,7,9,10,11,13,15,16,17,18,20,22,24,25,26,28,29,30)*2]+[(10,100,s*s) for s in (14,18,23,27,30)],
 'pilot':[(0,0,s*s) for s in (2,4,8,11,13,15,17,19,21,23,25,27,29,30)]+[(10,100,s*s) for s in (15,20,24,30)],
 'hold':[(0,0,s*s) for s in range(1,31)]*2,
 'extra':[(0,0,s*s) for s in range(1,31)],
 'stress':[(10,100,s*s) for s in (13,17,20,23,26,28,30)]*3+[(50,100,s*s) for s in (20,27,30)],
 'work':[(0,0,s*s) for s in (10,12,15,18,21,23,25,27,29,30)]+[(10,100,s*s) for s in (17,23,26,30)],
}[a.split]
a.out.mkdir(parents=True,exist_ok=True)
arr=[]
for i,(l,n,s) in enumerate(shape):
    key=f'ahc022-loss-aware-thermal-ultra-20261216/{a.split}/{i}'
    seed=int.from_bytes(hashlib.sha256(key.encode()).digest()[:8],'big')
    assert seed not in official
    arr.append((seed,l,n,s))
assert len(set(row[0] for row in arr))==len(arr)
seeds=(a.out/'seeds').resolve()
seeds.write_text(''.join(f'{seed} {l} {n} {s}\n' for seed,l,n,s in arr))
subprocess.run([a.gen.resolve(),seeds],cwd=a.out,check=True)
with (a.out/'meta.csv').open('w') as f:
    w=csv.writer(f,lineterminator='\n')
    w.writerow(['file','seed','L','N','S','input_sha256'])
    for i,(seed,l,n,s) in enumerate(arr):
        key=f'{i:04d}'
        q=(a.out/'in'/f'{key}.txt').read_bytes()
        ll,nn,ss=map(int,q.splitlines()[0].split())
        assert l in (0,ll) and n in (0,nn) and s==ss
        w.writerow([key,seed,ll,nn,ss,hashlib.sha256(q).hexdigest()])
