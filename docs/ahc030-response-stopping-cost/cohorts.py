from pathlib import Path
import argparse,csv,hashlib,subprocess,tempfile
p=argparse.ArgumentParser()
for f in ('tools','original_seeds','out'):p.add_argument(f,type=Path)
p.add_argument('cohort',choices=('probe','natural','few','large','rep-natural','rep-few','rep-large'))
p.add_argument('--limit',type=int)
a=p.parse_args()
tag='AHC030 adaptive two-step stop-cost 20261216 fresh v1'
raw=a.original_seeds.read_bytes()
assert hashlib.sha256(raw).hexdigest()=='45933552af3c557ff53d4e1397ef9fe10cedea89f10fe8140ceb489569dacea2'
avoid=set(map(int,raw.split()));assert len(avoid)==3000
avoid.update(map(int,Path(__file__).with_name('exclude-research-seeds.txt').read_text().split()))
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
few=[(10,2,.01),(10,2,.10),(12,2,.19),(15,3,.08),(15,3,.15),(17,3,.20),
     (10,4,.01),(11,5,.03),(13,5,.17),(14,6,.07),(20,4,.11),(20,7,.19)]
few_more=[(12,2,.05),(20,2,.19),(10,3,.15),(15,4,.02),(18,5,.12),(20,7,.18)]
large=[(10,8,.06),(14,10,.19),(17,12,.09),(19,17,.20),(20,20,.05),(20,9,.16)]
if a.cohort=='probe':ns=[(x,1)for x in few[:6]+large[:2]]
elif a.cohort=='few':ns=[(x,2)for x in few]
elif a.cohort=='large':ns=[(x,2)for x in large]
elif a.cohort=='rep-few':ns=[(x,3)for x in few_more]
elif a.cohort=='rep-large':
 ns=[(x,2)for x in [(11,8,.11),(13,9,.02),(15,10,.07),(16,12,.12),(18,14,.18),(19,17,.09),(20,19,.19),(20,20,.05)]]
elif a.cohort=='rep-natural':ns=[(None,a.limit or 24)]
else:ns=[(None,a.limit or 32)]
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
