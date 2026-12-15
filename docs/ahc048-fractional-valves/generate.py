#!/usr/bin/env python3
"""Reproduce isolated AHC048 developer, sealed holdouts and regime stress."""
import argparse,csv,hashlib,subprocess,tempfile
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument('tools',type=Path);p.add_argument('official',type=Path);p.add_argument('dest',type=Path)
p.add_argument('split',choices=['dev','pilot','held-a','held-b','stress','fraction','hybrid-pilot','hybrid-held'])
args=p.parse_args()
t=args.tools.resolve();d=args.dest.resolve();(d/'in').mkdir(parents=True,exist_ok=True)
excluded=set(map(int,args.official.read_text().split()))|set(map(int,Path(__file__).with_name('prior-seeds.txt').read_text().split()))
seen={hashlib.sha256(v.read_bytes()).digest() for v in (t/'in').glob('*.txt')}
configs={
'dev': [(14,()),(2,('--K','20','--D','300','--T','4000'))],
'pilot':[(14,()),(2,('--K','8','--D','1800','--T','4000'))],
'held-a':[(24,()),(2,('--K','20','--D','10','--T','4000')),(2,('--K','4','--D','2500','--T','4000'))],
'held-b':[(20,()),(2,('--K','6','--D','40','--T','4000')),(2,('--K','20','--D','6500','--T','64000'))],
'stress':[(4,('--K','4','--D','10','--T','4000')),(4,('--K','20','--D','10000','--T','4000')),(4,('--K','20','--D','200','--T','4000'))],
'fraction':[(3,('--K','6','--D','20','--T','64000')),(3,('--K','12','--D','100','--T','64000')),(3,('--K','20','--D','300','--T','45000')),(3,('--K','20','--D','1800','--T','4000'))],
'hybrid-pilot':[(8,()),(2,('--K','7','--D','300','--T','64000')),(2,('--K','10','--D','350','--T','24000')),(2,('--K','14','--D','900','--T','35000')),(2,('--K','20','--D','3000','--T','64000'))],
'hybrid-held':[(24,()),(2,('--K','8','--D','80','--T','35000')),(2,('--K','13','--D','180','--T','28000')),(2,('--K','19','--D','700','--T','35000')),(2,('--K','20','--D','4000','--T','64000'))]
}[args.split]
result=[]
with tempfile.TemporaryDirectory() as work:
    w=Path(work)
    for i,(n,opts) in enumerate(configs):
        seeds=[]
        for j in range(n):
            seed=int.from_bytes(hashlib.sha256(f'dot-ahc048-interval-pigment-v1/{args.split}/{i}/{j}'.encode()).digest()[:8],'big')
            assert seed not in excluded;excluded.add(seed);seeds.append(seed)
        s=w/f'{i:02}-seeds';s.write_text(''.join(f'{v}\n' for v in seeds))
        out=w/f'{i:02}-in'
        z=subprocess.run([t/'target/release/gen',s,'-v','-d',out,*opts],check=True,capture_output=True,text=True)
        for q,v in zip(csv.DictReader(z.stdout.splitlines()),seeds,strict=True):
            assert int(q['seed'])==v
            raw=(out/(q['file']+'.txt')).read_bytes();c=hashlib.sha256(raw).digest();assert c not in seen;seen.add(c)
            q['file']=f'{len(result):04}';q['sha256']=c.hex();q['group']='fixed' if opts else 'ordinary'
            (d/'in'/(q['file']+'.txt')).write_bytes(raw);result.append(q)
with (d/'manifest.csv').open('w') as f:
    w=csv.DictWriter(f,fieldnames=list(result[0]),lineterminator='\n');w.writeheader();w.writerows(result)
