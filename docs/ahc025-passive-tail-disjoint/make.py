from pathlib import Path
import hashlib,subprocess,json,tempfile,sys
gen,exclude,dev=map(Path,sys.argv[1:])
used=set(map(int,exclude.read_text().split()))
shapes=[(34,2,72),(46,3,174),(68,4,350),(91,5,708),(97,6,501),(88,7,432),(64,8,147),(100,10,986)]
with tempfile.TemporaryDirectory() as tmp:
 tmp=Path(tmp); t=tmp/'seeds'; ii=tmp/'in'
 def go(group):
  out=dev/group;(out/'in').mkdir(parents=True,exist_ok=False)
  rows=[]
  for shape in shapes if group=='focus' else [None]:
   nn=3 if shape else 320
   seeds=[int(hashlib.sha256(f'AHC025-passive-tail-only-20261216-fresh-{group}/{shape}/{i}'.encode()).hexdigest()[:16],16)for i in range(nn)]
   assert not(set(seeds)&used);used.update(seeds)
   t.write_text(''.join(f'{s}\n' for s in seeds))
   options=sum(([f'--{k}',str(v)]for k,v in zip('NDQ',shape)),[]) if shape else []
   subprocess.run([gen.resolve(),t,'--dir',ii,*options],capture_output=True,check=True)
   for idx,s in enumerate(seeds):
    b=(ii/f'{idx:04d}.txt').read_bytes()
    N,D,Q=map(int,b.splitlines()[0].split())
    if not shape and (Q>=10*N or D>10):continue
    if not shape and len(rows)>=36:break
    f=f'{len(rows):04d}';(out/'in'/f'{f}.txt').write_bytes(b)
    rows.append(dict(file=f,seed=s,N=N,D=D,Q=Q,input_sha256=hashlib.sha256(b).hexdigest()))
  assert len(rows)==(24 if group=='focus' else 36)
  (out/'manifest.json').write_text(json.dumps(rows,indent=2)+'\n')
 for g in ('focus','natural'):go(g)
