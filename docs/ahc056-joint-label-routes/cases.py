#!/usr/bin/env python3
from pathlib import Path
import argparse,csv,hashlib,subprocess
p=argparse.ArgumentParser()
for k in ['gen','official','work']:p.add_argument(k,type=Path)
p.add_argument('group',choices=['probe','natural','stress','rep','fixed','rep-stress','refine','refine-stress'])
a=p.parse_args()
official=a.official.read_bytes()
assert hashlib.sha256(official).hexdigest()=='c7a6f9526da67d83d1f8fed006e1b8f5edc8e4134444cf954e400a4dcd8bd130'
used={int(x)for x in official.split()};assert len(used)==2000
for f in (Path(__file__).parent/'excluded').glob('*.txt'):
    used.update(map(int,f.read_text().split()))
for f in a.work.glob('*/seed.txt'):
    used.update(map(int,f.read_text().split()))
count={'probe':8,'natural':28,'stress':64,'rep':52,'rep-stress':96,'fixed':8,'refine':32,'refine-stress':72}[a.group]
seed=[int.from_bytes(hashlib.sha256(f'ahc056/joint-selected-column/20261217/v1/{a.group}/{i}'.encode()).digest()[:8],'big')for i in range(count)]
assert not used&set(seed) and len(seed)==len(set(seed))
w=a.work/a.group;w.mkdir(parents=True,exist_ok=False)
f=w/'seed.txt';f.write_text(''.join(f'{s}\n'for s in seed))
j=subprocess.run([a.gen.resolve(),f.resolve(),'-d',(w/'all').resolve(),'-v'],capture_output=True,check=True,text=True)
r=list(csv.DictReader(j.stdout.splitlines()))
assert [int(x['seed'])for x in r]==seed
# Intentionally exercise long routes, selected on public input distance before solver runs.
# Raw discarded cases aren't used to decide modes or as a future holdout.
if a.group=='stress':r=sorted(sorted(r,key=lambda x:int(x['X']),reverse=True)[:16],key=lambda x:x['file'])
if a.group=='refine-stress':r=sorted(sorted(r,key=lambda x:int(x['X']),reverse=True)[:20],key=lambda x:x['file'])
if a.group=='rep-stress':r=sorted(sorted(r,key=lambda x:int(x['X']),reverse=True)[:24],key=lambda x:x['file'])
(w/'in').mkdir()
for i,x in enumerate(r):
    data=(w/'all'/f'{x["file"]}.txt').read_bytes()
    key=f'{i:04d}'
    (w/'in'/f'{key}.txt').write_bytes(data)
    x['generated_file']=x['file'];x['file']=key
    x['input_sha256']=hashlib.sha256(data).hexdigest()
with (w/'manifest.csv').open('w') as f:
    out=csv.DictWriter(f,list(r[0]),lineterminator='\n');out.writeheader();out.writerows(r)
print(a.group,len(r))
