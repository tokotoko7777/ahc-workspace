#!/usr/bin/env python3
"""Independent official generator with fixed phase cohort and authentic-seed exclusion."""
import argparse,csv,hashlib,subprocess,tempfile
from pathlib import Path
p=argparse.ArgumentParser()
for k in ('gen','exclude','out'):p.add_argument(k,type=Path)
p.add_argument('phase',choices=('balanced-dev','natural-dev','natural-iter','balanced-held','natural-held','stress','high-guard','low-exact-dev','balance-iterate','timing','middle-focus-dev','natural-select-dev','middle-select-dev'))
a=p.parse_args()
out=a.out/a.phase;out.mkdir(exist_ok=True,parents=True)
used=set(map(int,a.exclude.read_text().split()));assert len(used)==5000
gen=a.gen.resolve(); rows=[];seen=set()
forc=[
 (30,2,62),(40,3,85),(63,7,127),(100,25,215),(33,3,97),(52,9,145),(71,3,202),(100,16,294),
 (30,2,95),(43,10,133),(78,16,244),(100,25,330),(35,3,155),(65,3,281),(85,12,390),(100,19,491),
 (41,2,240),(60,7,470),(79,15,722),(100,25,985),(35,4,344),(57,3,546),(85,3,847),(100,13,940),
]
stress=[(30,2,60),(30,7,89),(100,25,200),(100,5,298),(100,2,301),(100,25,320),
 (97,2,480),(98,24,552),(98,4,887),(100,3,999),(100,25,999),(100,18,950)]
guard=[(30,2,300),(30,6,500),(53,2,600),(100,2,3200),(100,25,3190),(100,25,1005),(81,7,1990),(96,3,966),(85,19,1200),(71,17,2200),(98,9,1081),(45,3,505)]
exact=[(30,2,60),(33,3,67),(40,2,98),(43,3,91),(60,2,180),(60,3,181),
       (40,4,220),(40,3,365),(70,4,400),(80,2,760),(100,3,501),(100,2,999)]
focus=[(n,d,k*n) for n in (33,57,83,100) for d in (2,3,4,7) for k in (3,6,9)]
counts={'middle-select-dev':2,'middle-focus-dev':2,'balanced-dev':3,'balanced-held':5,'balance-iterate':4,'stress':5,'timing':6,'high-guard':3,'low-exact-dev':5}
nat={'natural-dev':90,'natural-iter':120,'natural-held':150,'natural-select-dev':126}
def seed(i):
    s=int(hashlib.sha256(f'ahc025-common-weighing-basis-20261216-v1/{a.phase}/{i}'.encode()).hexdigest()[:16],16)
    assert s not in used;used.add(s);return s
def collect(inp,i,shape,sd):
    data=(inp/f'{i:04d}.txt').read_bytes()
    n,d,q=map(int,data.splitlines()[0].split())
    assert (q>=10*n)==(a.phase=='high-guard')
    digest=hashlib.sha256(data).hexdigest(); assert digest not in seen;seen.add(digest)
    file=f'{len(rows):04d}';(out/f'{file}.txt').write_bytes(data)
    rows.append(dict(file=file,seed=sd,N=n,D=d,Q=q,input_sha256=digest,phase=a.phase,shape=shape))
with tempfile.TemporaryDirectory() as s:
    p=Path(s); tape=p/'seeds'; inp=p/'in'
    if a.phase in nat:
        seeds=[seed(i) for i in range(800)]
        tape.write_text(''.join(f'{i}\n' for i in seeds))
        subprocess.run([gen,tape,'--dir',inp],check=True,capture_output=True)
        for i,sd in enumerate(seeds):
            n,d,q=map(int,(inp/f'{i:04d}.txt').read_bytes().splitlines()[0].split())
            if q<10*n:collect(inp,i,-1,sd)
            if len(rows)==nat[a.phase]:break
        assert len(rows)==nat[a.phase]
    else:
        spec=focus if a.phase in ('middle-focus-dev','middle-select-dev') else guard if a.phase=='high-guard' else stress if a.phase in ('stress','timing') else exact if a.phase=='low-exact-dev' else forc
        R=counts[a.phase]
        for j,(n,d,q) in enumerate(spec):
            sd=[seed(j*R+i) for i in range(R)]
            tape.write_text(''.join(f'{i}\n' for i in sd))
            subprocess.run([gen,tape,'--dir',inp,'--N',str(n),'--D',str(d),'--Q',str(q)],check=True,capture_output=True)
            for i,x in enumerate(sd):collect(inp,i,j,x)
with (a.out/(a.phase+'.csv')).open('w') as f:
    w=csv.DictWriter(f,fieldnames=list(rows[0]),lineterminator='\n');w.writeheader();w.writerows(rows)
print(a.phase,len(rows))
