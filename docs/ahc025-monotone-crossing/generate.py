#!/usr/bin/env python3
from pathlib import Path
from hashlib import sha256
import argparse,csv,subprocess,tempfile
p=argparse.ArgumentParser()
p.add_argument('tools',type=Path);p.add_argument('seeds',type=Path);p.add_argument('out',type=Path)
p.add_argument('fold',choices=['dev','pilot','held-a','held-b','edge','transition','hedge'])
p.add_argument('--exclude',type=Path,action='append',default=[])
a=p.parse_args(); t=a.tools.resolve(); dest=a.out.resolve();(dest/'in').mkdir(parents=True,exist_ok=True)
prior={int(v) for v in a.seeds.read_text().split()}
for q in a.exclude:
 prior|={int(x['seed']) for x in csv.DictReader(q.open())}
cohorts=[
 ('low',[(35,4,76),(60,12,128),(90,4,219),(100,25,209),(55,9,158),(70,4,197)]),
 ('mid',[(44,3,190),(60,14,251),(80,8,410),(96,16,589),(50,3,371),(65,12,436)]),
 ('high',[(40,3,850),(55,12,850),(80,5,1850),(100,24,3050),(96,4,2880),(61,8,1780)])
]
edges=[('edge',[(100,2,3200),(100,2,200),(100,25,3200),(100,25,200),(30,2,64),(30,7,960),(99,3,1320),(71,17,320)])]
bridge=[('trans',[(30,3,300),(45,8,449),(83,6,830),(82,19,901),(100,4,1010),(100,23,1090),(64,5,760),(60,14,709),(50,2,630),(93,7,1390),(100,21,1500),(80,8,924)])]
hedge=[('two-groups',[(30,2,430),(32,2,960),(44,2,1040),(52,2,1580),(72,2,1100),(75,2,2230),(100,2,2390),(100,2,3200)])]
dims=edges if a.fold=='edge' else bridge if a.fold=='transition' else hedge if a.fold=='hedge' else cohorts
nrep={'dev':2,'pilot':2,'held-a':4,'held-b':2,'edge':2,'transition':2,'hedge':4}[a.fold]
rows=[]; used=set();known={sha256(f.read_bytes()).hexdigest() for f in (t/'in').glob('*.txt')}
with tempfile.TemporaryDirectory() as z:
 z=Path(z)
 j=0
 for level,scenarios in dims:
  for i,(n,d,q) in enumerate(scenarios):
   b=z/f'gen{j}';j+=1;b.mkdir()
   dt=[]
   for r in range(nrep):
    key=f'AHC025-midpoint-crossing-ultra/{a.fold}/{level}/{i}/{r}'
    seed=int.from_bytes(sha256(key.encode()).digest()[:8],'big')
    assert seed not in prior and seed not in used;used.add(seed);dt.append(seed)
   f=b/'seeds';f.write_text(''.join(f'{v}\n' for v in dt))
   subprocess.run([t/'target/release/gen',f,'--N',str(n),'--D',str(d),'--Q',str(q)],cwd=b,check=True)
   for k,v in enumerate(dt):
    data=(b/'in'/f'{k:04d}.txt').read_bytes()
    assert data.splitlines()[0].decode()==f'{n} {d} {q}'
    h=sha256(data).hexdigest();assert h not in known;known.add(h)
    file=f'{len(rows):04d}';(dest/'in'/f'{file}.txt').write_bytes(data)
    rows.append(dict(file=file,seed=v,N=n,D=d,Q=q,level=level,input_sha256=h))
with (dest/'meta.csv').open('w') as f:
 w=csv.DictWriter(f,fieldnames=list(rows[0]),lineterminator='\n');w.writeheader();w.writerows(rows)
