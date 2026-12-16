from pathlib import Path
import argparse,csv,hashlib,subprocess
p=argparse.ArgumentParser()
for k in ('gen','official','work'):p.add_argument(k,type=Path)
p.add_argument('group',choices=('natural','long'))
a=p.parse_args()
off=a.official.read_bytes()
assert hashlib.sha256(off).hexdigest()=='c7a6f9526da67d83d1f8fed006e1b8f5edc8e4134444cf954e400a4dcd8bd130'
used={int(v)for v in off.split()};assert len(used)==2000
for f in sorted((Path(__file__).parent/'excluded').glob('*.txt')):
 used.update(map(int,f.read_text().split()))
for f in a.work.glob('*/seed.txt'):used.update(map(int,f.read_text().split()))
n=60 if a.group=='natural' else 128
seeds=[int.from_bytes(hashlib.sha256(f'ahc056/capacity-independent-verification/20261217/v1/{a.group}/{i}'.encode()).digest()[:8],'big')for i in range(n)]
assert len(set(seeds))==n and not used&set(seeds)
w=a.work/a.group;w.mkdir(parents=True,exist_ok=False)
f=w/'seed.txt';f.write_text(''.join(f'{s}\n'for s in seeds))
z=subprocess.run([a.gen.resolve(),f.resolve(),'-d',(w/'all').resolve(),'-v'],check=True,capture_output=True,text=True)
rows=list(csv.DictReader(z.stdout.splitlines()))
assert [int(r['seed'])for r in rows]==seeds
if a.group=='long':rows=sorted(sorted(rows,key=lambda r:(-int(r['X']),r['file']))[:32],key=lambda r:r['file'])
(w/'in').mkdir()
for i,x in enumerate(rows):
 d=(w/'all'/f"{x['file']}.txt").read_bytes();k=f'{i:04}'
 (w/'in'/f'{k}.txt').write_bytes(d)
 x['generated_file']=x['file'];x['file']=k
 x['input_sha256']=hashlib.sha256(d).hexdigest()
with (w/'manifest.csv').open('w') as f:
 w0=csv.DictWriter(f,list(rows[0]),lineterminator='\n');w0.writeheader();w0.writerows(rows)
print(a.group,len(rows),len(seeds))
