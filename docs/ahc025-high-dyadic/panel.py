"""Fixed public-shape test panels. No official original cases are generated here."""
import csv,subprocess,tempfile,json,sys,hashlib
from pathlib import Path
from run import sha
folder=Path('dev')
kind=sys.argv[1]
assert kind in ('stress','guard','dev-edge')
if kind!='dev-edge':
 m=json.loads(Path('FREEZE.json').read_bytes())
 assert m['complete'] and all(sha(Path(k).read_bytes())==h for k,h in m['files'].items())
stress=[
 (30,3,300),(30,7,960),(43,5,430),(61,15,610),(66,3,2112),(75,4,2400),
 (84,10,2500),(91,15,910),(100,3,3200),(100,7,3200),(100,25,3200),(100,25,1000)]
guard=[(30,2,300),(60,5,599),(60,4,120),(50,9,499),(100,2,3198),(100,25,999),(98,21,196),(73,16,729)]
shapes={'stress':stress,'guard':guard,'dev-edge':stress+guard}[kind]
reps={'stress':4,'guard':3,'dev-edge':1}[kind]
used=set(map(int,Path('exclusions.txt').read_bytes().split()))
for x in folder.glob('*/all_seeds.txt'):used.update(map(int,x.read_bytes().split()))
out=folder/kind;out.mkdir()
rows=[]
for i,sh in enumerate(shapes):
 n,d,q=sh;assert 30<=n<=100 and 2<=d<=n//4 and 2*n<=q<=32*n
 seeds=[int(sha(f'ahc025-high-dyadic-confirm-20261217-v1/{kind}/{i}/{j}'.encode())[:16],16)for j in range(reps)]
 assert len(set(seeds)-used)==reps;used.update(seeds)
 with tempfile.TemporaryDirectory()as td:
  t=Path(td); inp=t/'seeds.txt'
  inp.write_text(''.join(f'{s}\n'for s in seeds))
  subprocess.run(['tools/target/release/gen',inp,'--dir',td,'--N',str(n),'--D',str(d),'--Q',str(q)],check=True)
  for j,s in enumerate(seeds):
   data=(t/f'{j:04}.txt').read_bytes();k=f'{len(rows):04}'
   assert list(map(int,data.splitlines()[0].split()))==list(sh)
   (out/(k+'.txt')).write_bytes(data)
   rows.append(dict(file=k,seed=s,idx=i*reps+j,N=n,D=d,Q=q,band='low'if q<3*n else 'mid'if q<10*n else 'high',input_sha256=sha(data)))
(out/'all_seeds.txt').write_text(''.join(f"{r['seed']}\n" for r in rows))
with (out/'manifest.csv').open('w')as f:
 w=csv.DictWriter(f,fieldnames=rows[0],lineterminator='\n');w.writeheader();w.writerows(rows)
print(kind,len(rows),sha((out/'manifest.csv').read_bytes()))
