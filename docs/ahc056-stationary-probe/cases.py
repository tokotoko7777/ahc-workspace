from pathlib import Path
import argparse,csv,hashlib,subprocess
p=argparse.ArgumentParser()
for k in ('gen','official','work'):p.add_argument(k,type=Path)
p.add_argument('group',choices=('fixed','probe','refine'))
a=p.parse_args()
r=a.official.read_bytes()
assert hashlib.sha256(r).hexdigest()=='c7a6f9526da67d83d1f8fed006e1b8f5edc8e4134444cf954e400a4dcd8bd130'
used={int(k)for k in r.split()};assert len(used)==2000
for f in (Path(__file__).parent/'excluded').glob('*.txt'):used.update(map(int,f.read_text().split()))
for f in a.work.glob('*/seed.txt'):used.update(map(int,f.read_text().split()))
n={'fixed':8,'probe':12,'refine':24}[a.group]
ss=[int.from_bytes(hashlib.sha256(f'ahc056/stationary-micro-program/20261217/v1/{a.group}/{i}'.encode()).digest()[:8],'big')for i in range(n)]
assert len(set(ss))==n and not (used&set(ss))
w=a.work/a.group;w.mkdir(parents=True,exist_ok=False)
f=w/'seed.txt';f.write_text(''.join(str(x)+'\n'for x in ss))
q=subprocess.run([a.gen.resolve(),f.resolve(),'-d',(w/'all').resolve(),'-v'],check=True,capture_output=True,text=True)
rows=list(csv.DictReader(q.stdout.splitlines()));assert [int(x['seed'])for x in rows]==ss
(w/'in').mkdir()
for i,x in enumerate(rows):
 data=(w/'all'/f"{x['file']}.txt").read_bytes();k=f'{i:04}'
 (w/'in'/f'{k}.txt').write_bytes(data)
 x['generated_file']=x['file'];x['file']=k;x['input_sha256']=hashlib.sha256(data).hexdigest()
with (w/'manifest.csv').open('w')as fp:
 out=csv.DictWriter(fp,list(rows[0]),lineterminator='\n');out.writeheader();out.writerows(rows)
print(a.group,len(rows))
