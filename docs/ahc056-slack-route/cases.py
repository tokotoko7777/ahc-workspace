from pathlib import Path
import argparse,csv,hashlib,subprocess
from fractions import Fraction
p=argparse.ArgumentParser()
for k in ['gen','official','work']:p.add_argument(k,type=Path)
p.add_argument('group',choices=['probe','fixed','natural','spare','tight','refprobe','refine','refine-spare','refine-tight'])
a=p.parse_args()
d=a.official.read_bytes()
assert hashlib.sha256(d).hexdigest()=='c7a6f9526da67d83d1f8fed006e1b8f5edc8e4134444cf954e400a4dcd8bd130'
used={int(k)for k in d.split()};assert len(used)==2000
for f in (Path(__file__).parent/'excluded').glob('*.txt'):used.update(map(int,f.read_text().split()))
for f in a.work.glob('*/seed.txt'):used.update(map(int,f.read_text().split()))
m={'probe':8,'fixed':8,'natural':24,'spare':64,'tight':64,'refprobe':12,'refine':36,'refine-spare':80,'refine-tight':80}[a.group]
seed=[int.from_bytes(hashlib.sha256(f'ahc056/slack-plus-two-local-layers/20261217/v1/{a.group}/{i}'.encode()).digest()[:8],'big')for i in range(m)]
assert len(set(seed))==m and not used&set(seed)
w=a.work/a.group;w.mkdir(parents=True,exist_ok=False);f=w/'seed.txt'
f.write_text(''.join(f'{s}\n'for s in seed))
z=subprocess.run([a.gen.resolve(),f.resolve(),'-d',(w/'all').resolve(),'-v'],check=True,capture_output=True,text=True)
rows=list(csv.DictReader(z.stdout.splitlines()));assert [int(x['seed'])for x in rows]==seed
def frac(r):return Fraction(int(r['T'])-int(r['X']),int(r['X']))
if a.group.endswith(('spare','tight')):
    n=16 if a.group in ('spare','tight')else 20
    k=1 if a.group.endswith('tight')else -1
    rows=sorted(sorted(rows,key=lambda r:(k*frac(r),r['file']))[:n],key=lambda r:r['file'])
(w/'in').mkdir()
for i,x in enumerate(rows):
 d=(w/'all'/f"{x['file']}.txt").read_bytes();k=f'{i:04}'
 (w/'in'/f'{k}.txt').write_bytes(d)
 x['generated_file']=x['file'];x['file']=k;x['input_sha256']=hashlib.sha256(d).hexdigest()
with (w/'manifest.csv').open('w')as f:
 w0=csv.DictWriter(f,list(rows[0]),lineterminator='\n');w0.writeheader();w0.writerows(rows)
print(a.group,len(rows),len(seed))
