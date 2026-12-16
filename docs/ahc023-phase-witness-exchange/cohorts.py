from pathlib import Path
import hashlib,json,subprocess,sys
home=Path(__file__).resolve().parent
gen,old,root=map(lambda p:Path(p).resolve(),sys.argv[1:4])
phase=sys.argv[4]
n={"dev":16,"iter":24,"repeat":24,"slice":32,"finaldev":40,"longdev":32,"follow":28,"fixed":12,"holdout":64,"stress":32}[phase]
d=root/phase;d.mkdir(exist_ok=True,parents=True)
used=set(map(int,old.read_text().split()))
for f in (home/'excluded').glob('*.txt'):
 used.update(int(x) for x in f.read_text().split() if x.isdigit())
keys=[]
for i in range(400 if phase=='stress' else n):
 k=i%4
 x=int(hashlib.sha256(f'official-AHC023-gate-exchange/20261216/v1/{phase}/{i}'.encode()).hexdigest()[:16],16)
 x=x//4*4+k; assert x not in used; used.add(x);keys.append(x)
f=d/'seeds.txt';f.write_text(''.join(f'{i}\n' for i in keys))
if not (d/'in').exists():subprocess.run([gen,f],cwd=d,check=True,capture_output=True)
out=[[] for _ in range(4)]
for i,s in enumerate(keys):
 name=f'{i:04}';x=(d/'in'/f'{name}.txt').read_bytes()
 cs=x.split();K=int(cs[43]);a=list(map(int,cs[44:]));assert len(a)==2*K
 supply=sum(e-t+1 for t,e in zip(a[::2],a[1::2],strict=True))
 if phase=='stress' and not (supply<=45200 or supply>=74700):continue
 if len(out[s%4])>=n//4:continue
 out[s%4].append(dict(file=name,seed=s,d=s%4+1,supply=supply,input_sha=hashlib.sha256(x).hexdigest()))
assert all(len(r)==n//4 for r in out)
m=[x for p in zip(*out,strict=True) for x in p]
(d/'manifest.json').write_text(json.dumps(m,indent=2)+'\n')
