"""Freeze only the nine new seed IDs and old exclusions; no generator or solver."""
from pathlib import Path
from hashlib import sha256
from collections import defaultdict
import csv,json,sys
base=Path(sys.argv[1]).resolve();out=Path(sys.argv[2]).resolve()
old=base/'ahc048_dose_residue_balance_20261217'
wide=base/'ahc048_k6_wide_gate_20261217/run/frozen'
q24=base/'q24-pool-root.67PNHNFB/run-q24/frozen/seeds0.txt'
q19=base/'q19-pool-root.YyDSrFGB/run-q19/frozen/seeds0.txt'
paths=[(wide/'excluded-seeds.txt','seeds'),(wide/'generated.csv','metadata'),(q19,'seeds'),(q24,'seeds'),
       (old/'run/k5-formal-probe-plan/solo.csv','metadata')]
sha=lambda x:sha256(x).hexdigest()
assert sha(q24.read_bytes())=='a7daeebc29b714c873cde00fafddcc92e1761d233e829684a48e9cf959a21422'
assert len(set(map(int,q24.read_bytes().split())))==256
assert not out.exists();out.mkdir(parents=True)
used=set();hs={};old_input=set((wide/'excluded-input-hashes.txt').read_text().split())
for f,kind in paths:
    x=f.read_bytes();hs[str(f.relative_to(base))]=sha(x)
    if kind=='seeds':used.update(map(int,x.split()))
    else:
        for r in csv.DictReader(f.open()):
            used.add(int(r['seed']))
            h=r.get('input_sha',r.get('sha256',''))
            if len(h)==64:old_input.add(h)
assert sha(q19.read_bytes())=='b8902bc1830f3bff76c29a93b4e51eec7310bd319875fa6f1b7a61343e6f2c97'
tag='AHC048/K6-q30/formal-probes/independent-v1/20261217'
points=[('K4-old-on',4,12004,None),('K4-old-off',4,12003,None),
        ('K5-old-on',5,14005,None),('K5-old-off',5,14004,None),
        ('K6-new-boundary-highD',6,16006,10000),('K6-new-long-lowD',6,64000,10),
        ('K6-below-new-boundary',6,16005,None),('K6-short',6,4000,None),
        ('K20-legacy-long',20,64000,None)]
r=[]
for i,(label,k,t,d) in enumerate(points):
    z=int.from_bytes(sha256(f'{tag}/{i}/{label}'.encode()).digest()[:8],'big')
    assert z not in used and z not in {x['seed'] for x in r}
    r.append(dict(file=f'solo-{i:02d}',seed=z,K=k,T=t,D=d if d is not None else '',label=label))
with (out/'solo9-planned.csv').open('x') as f:
    w=csv.DictWriter(f,list(r[0]),lineterminator='\n');w.writeheader();w.writerows(r)
(out/'excluded-seeds.txt').write_text(''.join(f'{d}\n' for d in sorted(used)))
(out/'excluded-input-hashes.txt').write_text(''.join(f'{q}\n' for q in sorted(old_input)))
(out/'source-hashes.json').write_text(json.dumps(hs,indent=2,sort_keys=True)+'\n')
print('solo9 identifiers frozen; generation=0, solver=0; excluded',len(used),'IDs including q19/q24 256+256 and all wide 200')
