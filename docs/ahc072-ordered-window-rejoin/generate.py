#!/usr/bin/env python3
import argparse,csv,hashlib,subprocess,tempfile
from pathlib import Path
p=argparse.ArgumentParser()
for k in ('tools','official','out'):p.add_argument(k,type=Path)
p.add_argument('fold',choices=['dev','pilot','windows','held','stress','held2','stress2','follow','construct','tune2','finaldev','challenge'])
p.add_argument('--prior',type=Path,action='append',default=[])
a=p.parse_args(); gen=(a.tools/'gen').resolve();out=a.out.resolve();(out/'in').mkdir(parents=True,exist_ok=True)
def sha(x):return hashlib.sha256(x).hexdigest()
official=a.official.read_bytes()
assert sha(official)=='67cf8463e118af25951c5e583a5b41607e58143174ac6aa6ca8477285fa70323'
used=set(map(int,official.split()))|set(range(100))|set(range(72121000,72123000))
seen=set()
for old in a.prior:
    for row in csv.DictReader(old.open()):
        used.add(int(row['seed']))
        if 'input_sha256'in row:seen.add(row['input_sha256'])
specs=[('natural',[]),('dense','20 8 .62 .17'.split()),('maze','20 9 .49 .38'.split()),
       ('few','16 4 .58 .16'.split()),('many','16 12 .30 .32'.split()),('sparse','13 9 .20 .38'.split())]
counts={'dev':(16,5,5,5,4,5),'pilot':(20,5,5,5,5,5),'windows':(10,4,4,2,2,2),
        'held':(40,10,10,10,10,10),'stress':(0,8,8,8,8,8),'held2':(40,10,10,10,10,10),
        'stress2':(0,8,8,8,8,8),'follow':(22,8,8,8,8,8),'construct':(16,6,6,6,6,6),'tune2':(24,6,6,6,6,6),'finaldev':(24,8,8,8,8,8),'challenge':()}[a.fold]
if a.fold=='challenge':
    specs=[(f'N20K12-rho{rho}-beta{beta}',['20','12',str(rho),str(beta)])
           for rho in (.25,.45,.62) for beta in (.05,.25,.39)]
    counts=[4]*len(specs)
fields='file seed N K M walls profile input_sha256'.split()
with tempfile.TemporaryDirectory() as td,(out/'meta.csv').open('w') as f:
    w=csv.DictWriter(f,fieldnames=fields,lineterminator='\n');w.writeheader()
    base=Path(td);i=0
    for (profile,fix),ct in zip(specs,counts,strict=True):
        if not ct:continue
        keys=[int(sha(f'AHC072-staged-cargo-rejoin-v1/{a.fold}/{profile}/{j}'.encode())[:16],16) for j in range(ct)]
        assert not(set(keys)&used);used.update(keys)
        (base/'seeds').write_text(''.join(f'{x}\n'for x in keys))
        extra=[y for x in zip(['--fix-n','--fix-k','--fix-rho','--fix-beta'],fix) for y in x]
        q=subprocess.run([gen,base/'seeds','--dir',base/'in','--verbose',*extra],capture_output=True,check=True)
        rows=list(csv.DictReader(q.stdout.decode().splitlines()));assert len(rows)==ct
        for r,k in zip(rows,keys,strict=True):
            assert int(r['seed'])==k
            data=(base/'in'/(r['file']+'.txt')).read_bytes()
            h=sha(data);assert h not in seen;seen.add(h)
            r.update(file=f'{i:04d}',profile=profile,input_sha256=h)
            (out/'in'/(r['file']+'.txt')).write_bytes(data);w.writerow(r);i+=1
