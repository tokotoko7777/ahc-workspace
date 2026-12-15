import argparse,csv,hashlib,subprocess
from collections import defaultdict
from pathlib import Path
a=argparse.ArgumentParser()
for k in ('gen','original','out'):a.add_argument(k,type=Path)
a.add_argument('split',choices=['dev','pilot','hold','extra','fixed'])
r=a.parse_args()
r.out.mkdir(parents=True,exist_ok=True)
orig=set(map(int,r.original.read_text().splitlines()))
group={
'dev':[(m,u,4) for m in (2,4,7) for u in (1,3,5)],
'pilot':[(m,u,3) for m in (2,3,6) for u in (1,4,5)],
'hold':[(m,u,6) for m in (2,4,7) for u in (1,3,5)],
'extra':[(m,u,4) for m in (2,3,6) for u in (1,2,5)],
'fixed':[(m,u,2) for m in (2,5,8) for u in (1,4)],
}[r.split]
res=[]
for m,u,n in group:
    d=r.out/f'{m}-{u}'
    ins=d/'in';ins.mkdir(parents=True,exist_ok=True)
    seeds=[int.from_bytes(hashlib.sha256(f'ahc061-conditional-moment-20261216/{r.split}/{m}/{u}/{i}'.encode()).digest()[:8],'big') for i in range(n)]
    assert not any(v in orig for v in seeds)
    f=d/'seeds.txt';f.write_text(''.join(f'{s}\n' for s in seeds))
    scr=subprocess.run([r.gen.resolve(),f.resolve(),'-v','--M',str(m),'--U',str(u),'-d',ins.resolve()],check=True,capture_output=True,text=True).stdout
    for z,seed in zip(csv.DictReader(scr.splitlines()),seeds,strict=True):
        data=(ins/(z['file']+'.txt')).read_bytes()
        assert [10,m,100,u]==list(map(int,data.splitlines()[0].split()))
        res.append((seed,m,u,data))
# Deterministic interleaving for paired comparison / sharding.
res.sort(key=lambda t:t[0])
d=r.out/'in';d.mkdir(exist_ok=True)
with (r.out/'meta.csv').open('w') as f:
    w=csv.writer(f,lineterminator='\n');w.writerow(('file','seed','M','U','sha256'))
    for i,(seed,m,u,blob) in enumerate(res):
        x=f'{i:04d}'
        (d/(x+'.txt')).write_bytes(blob)
        w.writerow((x,seed,m,u,hashlib.sha256(blob).hexdigest()))
