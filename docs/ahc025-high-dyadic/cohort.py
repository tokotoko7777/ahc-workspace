import argparse,csv,subprocess,hashlib,json,tempfile
from pathlib import Path
sha=lambda s:hashlib.sha256(s).hexdigest()
p=argparse.ArgumentParser()
p.add_argument('name');p.add_argument('n',type=int)
p.add_argument('--region',choices=['all','lowmid','eligible','d2','mid','sparse','many','small','high','tight','macro','micro'],default='all')
p.add_argument('--gen',type=Path,default=Path('tools/target/release/gen'))
p.add_argument('--out',type=Path,default=Path('dev'))
a=p.parse_args()
if a.name.startswith(('hold','stress','guard')):
 z=json.loads(Path('FREEZE.json').read_bytes());assert z['complete']
 for k,v in z['files'].items(): assert sha(Path(k).read_bytes())==v
used=set(map(int,Path('exclusions.txt').read_bytes().split()))
for x in a.out.glob('*/all_seeds.txt'):used.update(map(int,x.read_bytes().split()))
folder=a.out/a.name;folder.mkdir(parents=True)
pool=a.n if a.region=='all' else max(80,35*a.n if a.region in ('d2','tight','macro','micro') else 10*a.n)
seeds=[]
for i in range(pool):
 seed=int(sha(f'ahc025-high-dyadic-confirm-20261217-v1/{a.name}/{i}'.encode())[:16],16)
 assert seed not in used
 seeds.append(seed);used.add(seed)
(folder/'all_seeds.txt').write_text(''.join(f'{k}\n' for k in seeds))
rows=[]
with tempfile.TemporaryDirectory() as td:
 subprocess.run([a.gen,folder/'all_seeds.txt','--dir',td],check=True)
 for i,s in enumerate(seeds):
  f=Path(td)/f'{i:04}.txt'
  data=f.read_bytes();n,d,q=map(int,data.splitlines()[0].split());lowmid=q<10*n
  ok={'all':True,'lowmid':lowmid,'eligible':not lowmid and d>=3,'d2':lowmid and d==2,'mid':3*n<=q<10*n,'sparse':q<3*n,'many':lowmid and d>=8,'small':lowmid and 3<=d<=7,'high':not lowmid,'tight':d>=8 and q<4*n,'macro':lowmid and d>=5 and n>=6*d,'micro':lowmid and d>=5 and n<6*d}[a.region]
  if not ok:continue
  k=f'{len(rows):04}';(folder/(k+'.txt')).write_bytes(data)
  rows.append(dict(file=k,seed=s,idx=i,N=n,D=d,Q=q,band='low' if q<3*n else 'mid' if lowmid else 'high',input_sha256=sha(data)))
  if len(rows)==a.n:break
assert len(rows)==a.n and len(set(x['input_sha256']for x in rows))==a.n
with (folder/'manifest.csv').open('w')as f:
 w=csv.DictWriter(f,fieldnames=rows[0],lineterminator='\n');w.writeheader();w.writerows(rows)
print(a.name,a.region,len(rows),sha((folder/'manifest.csv').read_bytes()))
