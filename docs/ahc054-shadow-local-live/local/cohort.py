#!/usr/bin/env python3
import argparse,csv,hashlib,subprocess
from pathlib import Path
here=Path(__file__).resolve().parent.parent
a=argparse.ArgumentParser()
a.add_argument('dest',type=Path);a.add_argument('split')
a.add_argument('count',type=int);a.add_argument('--stress',action='store_true')
b=a.parse_args(); dest=b.dest.resolve();dest.mkdir(parents=True)
prev=set(map(int,(here/'manual/prior-seeds.txt').read_text().split()))
for f in (here/'manual').glob('prior-*.csv'):
    prev.update(int(x['seed']) for x in csv.DictReader(f.open()))
seeds=[]
# No original contest seed file, test instance, result or hidden destination is used.
for j in range(b.count*(20 if b.stress else 1)):
    s=int.from_bytes(hashlib.sha256(f'AHC054/sight-certificate/2026-12-17/max/v1/{b.split}/{j}'.encode()).digest()[:8],'little')
    assert s not in prev
    seeds.append(s)
assert len(set(seeds))==len(seeds)
(dest/'stream.txt').write_text(''.join(f'{s}\n' for s in seeds))
gen=here/'official/target/release/gen'
subprocess.run([gen,dest/'stream.txt','-d',dest/'stream'],check=True)
(dest/'in').mkdir()
data=[]
for i,s in enumerate(seeds):
    f=dest/'stream'/f'{i:04d}.txt'
    text=f.read_bytes();n,gy,gx=map(int,text.splitlines()[0].split())
    k=sum(z.count(b'T') for z in text.splitlines()[1:n+1]);density=k/(n*n)
    layer='natural'
    if b.stress:
        if n>=36 and density>=.127:layer='large-dense'
        elif n>=35 and density<=.05:layer='large-open'
        else:continue
        if sum(r['layer']==layer for r in data)>=b.count//2:continue
    j=f'{len(data):04d}'
    (dest/'in'/(j+'.txt')).write_bytes(text)
    data.append(dict(split=b.split,idx=j,seed=s,N=n,K=k,gy=gy,gx=gx,input_sha=hashlib.sha256(text).hexdigest(),layer=layer))
    if len(data)==b.count:break
assert len(data)==b.count
with (dest/'meta.csv').open('w') as f:
    w=csv.DictWriter(f,fieldnames=list(data[0]),lineterminator='\n');w.writeheader();w.writerows(data)
