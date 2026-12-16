#!/usr/bin/env python3
from pathlib import Path
import hashlib,json,subprocess,sys
gen,orig,work=map(lambda z:Path(z).resolve(),sys.argv[1:4])
name=sys.argv[4]
sizes={'trace':16,'fixed':12,'dev1':24,'dev2':32,'dev3':36,'dev4':24,'dev5':24,'holdout':80,'stress':32}
m=sizes[name]; pool=max(m,384 if name=='stress' else m)
out=work/name;out.mkdir(parents=True,exist_ok=True)
taken={int(q) for q in orig.read_text().split()}
for p in Path(__file__).resolve().parent.joinpath('excluded').glob('*.txt'):
    taken.update(int(q) for q in p.read_text().split() if q.isdigit())
for p in work.glob('*/manifest.json'):
    if p.parent!=out:taken.update(x['seed'] for x in json.loads(p.read_text()))
seed=[]
for i in range(pool):
    v=int.from_bytes(hashlib.sha256(f'20261216/ahc023/regraft-plant-inverse/1/{name}/{i}'.encode()).digest()[:8],'big')
    v=v&~3|i%4
    assert v not in taken;taken.add(v);seed.append(v)
f=out/'seeds.txt';f.write_text(''.join(f'{x}\n' for x in seed))
if not (out/'in').exists():subprocess.run([gen,f],cwd=out,check=True,capture_output=True)
r=[[] for _ in range(4)]
for i,v in enumerate(seed):
    z=v%4; stem=f'{i:04}'
    raw=(out/'in'/f'{stem}.txt').read_bytes()
    xs=raw.split();n=int(xs[43]);d=list(map(int,xs[44:]));assert len(d)==2*n
    supply=sum(e-s+1 for s,e in zip(d[::2],d[1::2],strict=True))
    if name=='stress' and 45200<supply<74700:continue
    if len(r[z])<m//4:r[z].append(dict(file=stem,seed=v,d=z+1,supply=supply,input_sha=hashlib.sha256(raw).hexdigest()))
assert all(len(q)==m//4 for q in r)
(out/'manifest.json').write_text(json.dumps([x for q in zip(*r,strict=True) for x in q],indent=2)+'\n')
