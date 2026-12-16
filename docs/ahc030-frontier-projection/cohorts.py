from pathlib import Path
import argparse,csv,hashlib,subprocess,tempfile
p=argparse.ArgumentParser()
for f in ('tools','original_seeds','out'):p.add_argument(f,type=Path)
p.add_argument('cohort',choices=('natural','medium','large','probe','rep-natural','rep-shape','rep-large'))
p.add_argument('--limit',type=int)
a=p.parse_args()
tag='AHC030 Maskable-vs-unmaskable choice and exact frontier 20261216 fresh v1'
raw=a.original_seeds.read_bytes()
assert hashlib.sha256(raw).hexdigest()=='45933552af3c557ff53d4e1397ef9fe10cedea89f10fe8140ceb489569dacea2'
avoid=set(map(int,raw.split()));assert len(avoid)==3000
avoid.update(map(int,Path(__file__).with_name('older-seeds.txt').read_text().split()))
# Exclude deterministic potential IDs of the previous authored experiments,
# without loading the inputs or using their archived scores.
for b in ('','-guard'):
 for c in ('dev','pilot','held-a','held-b','stress','stress-dev'):
  for i in range(12):
   for j in range(45):
    s=f'ahc030-factor-convolution-20261216{b}/{c}/{i}/{j}'
    avoid.add(int(hashlib.sha256(s.encode()).hexdigest()[:16],16))
for c in a.out.glob('*/meta.csv'):
 avoid.update(int(z['seed']) for z in csv.DictReader(c.open()))
for old in Path('../ahc030_support_active_20261216/dev').glob('*/meta.csv'):
 avoid.update(int(z['seed']) for z in csv.DictReader(old.open()))
out=a.out/a.cohort;(out/'in').mkdir(parents=True,exist_ok=False)
hashes={hashlib.sha256(x.read_bytes()).hexdigest() for x in (a.tools/'in').glob('*.txt')}
rows=[]
medium=[(10,4,.13),(11,5,.03),(14,6,.17),(17,7,.07),(20,4,.11),(20,6,.19),(17,5,.01),(13,7,.2)]
large=[(10,8,.06),(12,8,.13),(14,10,.19),(16,11,.03),(17,12,.09),(18,14,.15),(19,17,.2),(20,20,.05),(20,9,.16),(14,15,.04)]
other=[(11,4,.05),(12,5,.11),(13,6,.17),(14,7,.02),(16,8,.13),(18,10,.19),(19,12,.07),(20,16,.14)]
more_large=[(10,8,.17),(13,9,.03),(15,10,.11),(16,12,.18),(17,14,.15),(18,17,.09),(19,19,.02),(20,19,.19)]
ns=([(x,2) for x in medium] if a.cohort=='medium' else [(x,2) for x in large] if a.cohort=='large' else
    [(x,1) for x in [medium[1],medium[2],large[1],large[-2]]] if a.cohort=='probe' else
    [(x,2) for x in more_large] if a.cohort=='rep-large' else [(x,3) for x in other] if a.cohort=='rep-shape' else [(None,a.limit or 36)])
with tempfile.TemporaryDirectory() as temp:
 z=Path(temp)
 for i,(shape,c) in enumerate(ns):
  q=z/f'{i:03}';q.mkdir()
  v=[]
  for k in range(c):
   label=f'{tag}/{a.cohort}/{i}/{k}'
   x=int.from_bytes(hashlib.sha256(label.encode()).digest()[:8],'big')
   assert x not in avoid;avoid.add(x);v.append(x)
  f=q/'seeds';f.write_text(''.join(f'{v}\n' for v in v))
  opt=[] if shape is None else [str(z) for x,y in zip(('--N','--M','--eps'),shape,strict=True) for z in (x,y)]
  ans=subprocess.run([a.tools.resolve()/'target/release/gen',f,'--verbose',*opt],cwd=q,check=True,capture_output=True)
  meta=list(csv.DictReader(ans.stdout.decode().splitlines()));assert len(meta)==c
  for a0,x in zip(meta,v,strict=True):
   assert a0['seed']==str(x)
   data=(q/'in'/(a0['file']+'.txt')).read_bytes();hh=hashlib.sha256(data).hexdigest()
   assert hh not in hashes;hashes.add(hh)
   u=f'{len(rows):04d}';(out/'in'/f'{u}.txt').write_bytes(data)
   a0['file']=u;rows.append(dict(a0,input_sha256=hh,stratum='system-like' if shape is None else 'fixed'))
with (out/'meta.csv').open('w') as f:
 w=csv.DictWriter(f,fieldnames=list(rows[0]),lineterminator='\n');w.writeheader();w.writerows(rows)
print(a.cohort,len(rows))
