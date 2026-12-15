#!/usr/bin/env python3
import argparse,csv,hashlib,subprocess,tempfile
from pathlib import Path
p=argparse.ArgumentParser()
for k in ('tools','official','out'):p.add_argument(k,type=Path)
p.add_argument('fold',choices=['dev','pilot','held','stress','held2','stress2','traces','lowdev','lowpilot','lowheld','lowstress','lowheld2'])
p.add_argument('--prior',action='append',type=Path,default=[])
a=p.parse_args()
S=[(34,2,71),(60,14,129),(90,9,243),(100,25,216),(55,4,152),(44,3,190),
   (75,15,355),(80,8,410),(96,16,589),(83,20,811),(65,3,624),(50,11,480),
   (30,2,310),(70,3,810),(96,4,2870),(100,24,3050),(76,12,1500),(55,12,1180),
   (82,18,870),(44,7,456),(61,8,1800),(92,21,1853),(100,2,2120),(77,2,2190)]
R=[(100,2,3200),(95,3,2650),(64,16,2048),(100,25,3200),(32,8,320),(32,2,319),
   (30,2,960),(45,5,450),(98,19,1050),(100,25,200),(43,2,400),(100,4,999)]
L=[(32,2,64),(100,2,200),(100,25,200),(47,11,94),(30,7,60),(100,15,201),(97,23,195),(98,3,196)]
def hx(b):return hashlib.sha256(b).hexdigest()
excluded=set(map(int,a.official.read_text().split())); assert len(excluded)==5000
known={hx(f.read_bytes()) for f in (a.tools/'in').glob('*.txt')}
for f in a.prior:
    for r in csv.DictReader(f.open()):
        excluded.add(int(r['seed']))
        if 'input_sha256'in r:known.add(r['input_sha256'])
out=a.out.resolve();(out/'in').mkdir(parents=True,exist_ok=True)
tool=a.tools.resolve()/'target/release/gen'
rep={'dev':2,'pilot':2,'held':4,'stress':3,'held2':4,'stress2':3,'traces':1,'lowdev':4,'lowpilot':4,
     'lowheld':6,'lowstress':4,'lowheld2':6}[a.fold]
spec=(L if a.fold=='lowstress' else [x for x in S if x[2]<10*x[0]] if a.fold.startswith('low') else R if a.fold.startswith('stress') else S)
fl=open(out/'meta.csv','w')
wr=csv.writer(fl,lineterminator='\n');wr.writerow('file seed N D Q input_sha256'.split())
j=0
with tempfile.TemporaryDirectory() as q:
    q=Path(q)
    for n,d,k in spec:
        seeds=[int(hx(f'AHC025-Ultra-online-comparison-moments/{a.fold}/{n},{d},{k}/{r}'.encode())[:16],16) for r in range(rep)]
        assert not(set(seeds)&excluded)
        excluded.update(seeds)
        (q/'seeds').write_text(''.join(f'{x}\n' for x in seeds))
        subprocess.run([tool,q/'seeds','--N',str(n),'--D',str(d),'--Q',str(k)],cwd=q,check=True)
        for i,v in enumerate(seeds):
            data=(q/'in'/f'{i:04d}.txt').read_bytes()
            assert data.splitlines()[0].decode()==f'{n} {d} {k}'
            h=hx(data);assert h not in known;known.add(h)
            file=f'{j:04d}';j+=1;(out/'in'/f'{file}.txt').write_bytes(data)
            wr.writerow([file,v,n,d,k,h])
fl.close()
