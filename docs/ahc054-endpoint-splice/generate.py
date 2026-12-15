#!/usr/bin/env python3
from pathlib import Path
import csv,hashlib,subprocess,argparse,tempfile
p=argparse.ArgumentParser()
for a in ('gen','official','out'):p.add_argument(a,type=lambda s:Path(s).resolve())
p.add_argument('split',choices=['dev','pilot','stressdev','hold','extra','stress'])
p.add_argument("--batch",type=int,choices=[1,2,3],default=1)
q=p.parse_args()
def hashes(phase,count):
 return [int.from_bytes(hashlib.sha256(f'ahc054-endpoint-splice-20261216{("","-escrow","-race")[q.batch-1]}/{phase}/{i}'.encode()).digest()[:8],'little') for i in range(count)]
want={'dev':24,'pilot':24,'stressdev':16,'hold':42,'extra':34,'stress':24}[q.split]
edge=q.split in ('stress','stressdev')
S=q.out;S.mkdir(parents=True,exist_ok=True)
gen_seed=hashes(q.split, max(450,want) if edge else want)
old=set(map(int,(Path(__file__).parent/'old-research-seeds.txt').read_text().split()))|set(map(int,q.official.read_text().split()))
assert len(set(gen_seed))==len(gen_seed) and not(set(gen_seed)&old)
(S/'in').mkdir(exist_ok=True)
with tempfile.TemporaryDirectory() as u:
 u=Path(u);(u/'seeds').write_text(''.join(f'{x}\n'for x in gen_seed))
 subprocess.run([q.gen,u/'seeds','-d',u/'all'],check=True)
 rows=[]; layer={}; half=want//2
 for j,seed in enumerate(gen_seed):
  a=(u/'all'/f'{j:04d}.txt').read_bytes()
  n=int(a.split(maxsplit=1)[0]);k=sum(r.count(b'T')for r in a.splitlines()[1:n+1])
  l='representative'
  if edge:
   if n>=37 and k<=int(n*n*0.06):l='large-open'
   elif n>=30 and k>=int(n*n*0.13):l='obstructed'
   else:continue
   if layer.get(l,0)>=half:continue
  layer[l]=layer.get(l,0)+1
  i=f'{len(rows):04d}';(S/'in'/(i+'.txt')).write_bytes(a)
  rows.append([q.split,i,seed,n,k,hashlib.sha256(a).hexdigest(),l])
  if len(rows)==want:break
 assert len(rows)==want,(len(rows),layer)
 with (S/'meta.csv').open('w') as w:
  o=csv.writer(w,lineterminator='\n');o.writerow(('cohort','file','seed','N','K','input_sha','layer'));o.writerows(rows)
