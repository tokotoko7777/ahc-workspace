#!/usr/bin/env python3
from pathlib import Path
import hashlib,json,subprocess,sys
gen,original,work=map(lambda z: Path(z).resolve(),sys.argv[1:4])
name=sys.argv[4]
sizes={"trace":16,"pilot":12,"dev1":24,"dev2":32,"dev3":40,"dev4":20,"dev5":20,"fixed":12,"holdout":64,"stress":32}
n=sizes[name]
d=work/name; d.mkdir(exist_ok=True,parents=True)
exclude=set(map(int,original.read_text().split()))
for f in (Path(__file__).resolve().parent/'excluded').glob('*.txt'):
    exclude.update(int(x) for x in f.read_text().split() if x.isdigit())
for prior in work.glob('*/manifest.json'):
    if prior.parent==d:continue
    for row in json.loads(prior.read_text()):exclude.add(int(row['seed']))
seeds=[]
for i in range(320 if name=='stress' else n):
    v=int.from_bytes(hashlib.sha256(f'20261216/ahc023/atomic-gates-and-harvest/1/{name}/{i}'.encode()).digest()[:8],"big")
    v=(v&~3)|(i%4)
    assert v not in exclude; exclude.add(v);seeds.append(v)
f=d/'seeds.txt'; f.write_text(''.join(f'{i}\n' for i in seeds))
if not (d/'in').exists():subprocess.run([gen,f],cwd=d,check=True,capture_output=True)
rows=[[] for _ in range(4)]
for i,v in enumerate(seeds):
    k=v%4; file=f"{i:04}"; raw=(d/'in'/f'{file}.txt').read_bytes()
    data=raw.split(); m=int(data[43]); p=list(map(int,data[44:])); assert len(p)==2*m
    supply=sum(e-s+1 for s,e in zip(p[::2],p[1::2],strict=True))
    if name=='stress' and not (supply<=45200 or supply>=74700):continue
    if len(rows[k])==n//4:continue
    rows[k].append(dict(file=file,seed=v,d=k+1,supply=supply,input_sha=hashlib.sha256(raw).hexdigest()))
assert all(len(x)==n//4 for x in rows)
(d/'manifest.json').write_text(json.dumps([a for p in zip(*rows,strict=True) for a in p],indent=2)+'\n')
