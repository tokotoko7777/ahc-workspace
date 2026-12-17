#!/usr/bin/env python3
import csv,json,subprocess,hashlib,sys
from pathlib import Path
gen,base,stage=map(Path,sys.argv[1:4])
tag=sys.argv[4]
n=int(sys.argv[5])
assert tag in ('proof','dev','later','natural','tight')
exclude=set(map(int,(stage/'excluded.txt').read_text().split()))
for p in base.glob('*/manifest.json'):
    if p.parent.name!=tag:exclude|={x['seed'] for x in json.loads(p.read_text())}
for p in (stage/'results').glob('*-manifest.json'):
    if p.name!=tag+'-manifest.json':
        exclude|={x['seed'] for x in json.loads(p.read_text())}
root=base/tag
root.mkdir(parents=True,exist_ok=True)
def seed(j):return int.from_bytes(hashlib.sha256(f'AHC017-20261217/envelope-repair/{tag}/v1/{j}'.encode()).digest()[:8],'little')
prefix=300 if tag=='tight' else n
seeds=[seed(j) for j in range(prefix)]
assert len(set(seeds))==len(seeds) and not exclude.intersection(seeds)
p=root/'seeds.txt'
p.write_text(''.join(f'{s}\n' for s in seeds))
subprocess.run([gen.resolve(),p.resolve(),'-d',str((root/'in').resolve())],check=True)
rows=[]
for i,s in enumerate(seeds):
    file=f'{i:04}'
    data=(root/'in'/(file+'.txt')).read_bytes()
    N,M,D,K=map(int,data.splitlines()[0].split())
    slack=K-((M+D-1)//D)
    band=(0 if D<=13 else 1 if D<=22 else 2)
    if tag=='tight' and 4*K>5*((M+D-1)//D):continue
    if tag=='tight' and sum(r['band']==band for r in rows)>=n//3:continue
    rows.append(dict(file=file,seed=s,N=N,M=M,D=D,K=K,slack=slack,band=band,sha256=hashlib.sha256(data).hexdigest()))
assert len(rows)==n
f=root/'manifest.json';s=json.dumps(rows,indent=2)+'\n'
if f.exists():assert f.read_text()==s
else:f.write_text(s)
print(tag,n,hashlib.sha256(f.read_bytes()).hexdigest())
