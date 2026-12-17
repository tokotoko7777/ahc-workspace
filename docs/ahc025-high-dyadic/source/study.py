"""Isolated development. No reuse of hold/original cases. No scoring-tool modifications."""
import argparse,csv,hashlib,json,gzip,sys,os,subprocess,tempfile,pathlib,math,statistics
from pathlib import Path
sys.path.insert(0,'.')
from run import sha,test
from evidence import summary
p=argparse.ArgumentParser()
p.add_argument('--cpu',type=int,default=8)
p.add_argument('--tag',default='A')
p.add_argument('--count',type=int,default=72)
p.add_argument('--arms',nargs='+',default=['solver','same','adf','sites','fullvar','joint','both'])
p.add_argument('--name',default='debut')
p.add_argument("--prototype",default="develop")
a=p.parse_args();os.sched_setaffinity(0,{a.cpu})
here=Path('extra-research/high');src=here/(a.prototype+'.cpp');build=here/'build'/a.prototype
build.mkdir(exist_ok=True,parents=True)
assert sha(Path('solver.cpp').read_bytes())=='62e1af6fa41a0b9771226fefd7b4944bba785dfb5099e3c19ef9d76f7d16e318'
freeze=json.loads(Path('FREEZE.json').read_bytes())
assert freeze['binary_sha256']==sha(Path('build/solver').read_bytes())
bin=build/'prototype'
if not bin.is_file()or src.stat().st_mtime>bin.stat().st_mtime:
 subprocess.run(['g++','-std=gnu++23',str(src),'-o',str(bin)],check=True)
for arm in a.arms:
 path=build/arm
 link=Path(os.path.relpath('build/solver',build))if arm=='solver'else Path('prototype')
 if not path.exists():path.symlink_to(link)
 assert path.resolve()==(build/link).resolve()
folder=here/a.tag;folder.mkdir(exist_ok=True)
m=folder/'manifest.csv'
if not m.exists():
 used=set(map(int,Path('exclusions.txt').read_bytes().split()))
 for z in [*Path('dev').glob('*/all_seeds.txt'),*here.glob('*/all_seeds.txt')]:used.update(map(int,z.read_bytes().split()))
 seeds=[int(sha(f'ahc025-high-window-dec17-dyadic-v1/{a.tag}/{i}'.encode())[:16],16)for i in range(10*a.count)]
 assert len(set(seeds)-used)==len(seeds)
 s=folder/'all_seeds.txt';s.write_text(''.join(f'{v}\n'for v in seeds))
 rows=[]
 with tempfile.TemporaryDirectory()as td:
  subprocess.run(['tools/target/release/gen',s,'--dir',td],check=True)
  for j,r in enumerate(seeds):
   inp=(Path(td)/f'{j:04}.txt').read_bytes();n,d,q=map(int,inp.splitlines()[0].split())
   if q<10*n or d<3:continue
   k=f'{len(rows):04}';(folder/(k+'.txt')).write_bytes(inp)
   rows.append(dict(file=k,seed=r,idx=j,N=n,D=d,Q=q,band='high',input_sha256=sha(inp)))
   if len(rows)>=a.count:break
 assert len(rows)==a.count
 with m.open('x')as f:
  w=csv.DictWriter(f,fieldnames=list(rows[0]),lineterminator='\n');w.writeheader();w.writerows(rows)
rows=list(csv.DictReader(m.open()));assert len(rows)==a.count
root=folder/a.name;root.mkdir(exist_ok=True)
meta=dict(arms=a.arms,cpu=a.cpu,source_sha256=sha(src.read_bytes()),proto_sha256=sha(bin.read_bytes()),solver=freeze['binary_sha256'],manifest_sha256=sha(m.read_bytes()))
if (root/'run.json').exists():assert json.loads((root/'run.json').read_text())==meta
else:(root/'run.json').write_text(json.dumps(meta,indent=2)+'\n')
for arm in a.arms:(root/arm).mkdir(exist_ok=True)
seen={}
with (root/'measure.csv').open('a+')as f:
 f.seek(0)
 if f.readable():
  for z in csv.DictReader(f):seen[z['file'],z['arm']]=z
 f.seek(0,2);writer=None
 for i,r in enumerate(rows):
  fnum=r['file'];inp=(folder/(fnum+'.txt')).read_bytes();assert sha(inp)==r['input_sha256']
  k=i%len(a.arms)
  for j,arm in enumerate(a.arms[k:]+a.arms[:k]):
   if(fnum,arm)in seen:continue
   z,out,err=test('tools/target/release/tester',str(build/arm),inp);assert z['wall']<1.85
   record=dict(**r,arm=arm,order=j,**z)
   (root/arm/(fnum+'.txt.gz')).write_bytes(gzip.compress(out,compresslevel=2,mtime=0))
   (root/arm/(fnum+'.log.gz')).write_bytes(gzip.compress(err,compresslevel=2,mtime=0))
   if writer is None:
    writer=csv.DictWriter(f,fieldnames=record,lineterminator='\n')
    if not seen:writer.writeheader()
   writer.writerow(record);f.flush();seen[(fnum,arm)]=record
  if (i+1)%12==0:print('completed',a.tag,i+1,'/',a.count,flush=True)
assert len(seen)==a.count*len(a.arms)
def digest(rr):
 sub={}
 for arm in a.arms:
  pairs=[(seen[(r['file'],'solver')],seen[(r['file'],arm)])for r in rr]
  sub[arm]=summary(pairs)
 return sub
panel={'all':digest(rows)}
for label,func in [('lowD',lambda r:int(r['D'])<=7),('largeD',lambda r:int(r['D'])>=8),('below18N',lambda r:int(r['Q'])<18*int(r['N'])),('above18N',lambda r:int(r['Q'])>=18*int(r['N']))]:
 t=[r for r in rows if func(r)]
 if t:panel[label]=digest(t)
(root/'results.json').write_text(json.dumps(panel,indent=2)+'\n')
for arm,s in panel['all'].items():print(arm,*(f'{k}={s[k]}'for k in ('candidate','trim','win','tie','loss','geo','maxwall','cpu_new','same')))
