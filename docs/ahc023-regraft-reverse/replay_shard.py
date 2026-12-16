#!/usr/bin/env python3
"""Run one pinned official comparison shard; atomic one-line durable records."""
import argparse,csv,hashlib,os,sys,tempfile,time
from pathlib import Path
from replay import record

p=argparse.ArgumentParser()
for k in ('official_bin','inputs','seeds','solver','out','freeze','gate'):
    p.add_argument(k,type=lambda q:Path(q).resolve())
p.add_argument('--worker',type=int,required=True)
p.add_argument('--workers',type=int,required=True)
p.add_argument('--save-output',action='store_true')
z=p.parse_args()
import json
state=json.loads(z.freeze.read_text())
assert state['binary_sha256']==hashlib.sha256(z.solver.read_bytes()).hexdigest()
assert json.loads(z.gate.read_text())['eligible'] is True
seeds=[int(x) for x in z.seeds.read_text().split()]
assert len(seeds)==2000 and hashlib.sha256(z.seeds.read_bytes()).hexdigest()=='0c2ffe8037c0c232ed9775b89a892fc1f68709a1582c83fd6bb609244cefcf32'
out=z.out;out.mkdir(exist_ok=True,parents=True)
fields='index seed arm score area early planted seconds input_sha256 output_sha256 diagnostics'.split()
with tempfile.TemporaryDirectory() as t:
    root=Path(t)
    for j in range(z.worker,len(seeds),z.workers):
        stem=f'{j:04}';f=out/f'audit-{stem}.csv'
        if f.exists():
            with f.open() as ff:
                row=list(csv.DictReader(ff));assert len(row)==1 and int(row[0]['index'])==j and int(row[0]['seed'])==seeds[j]
                assert row[0]['input_sha256']==hashlib.sha256((z.inputs/f'{stem}.txt').read_bytes()).hexdigest()
                assert row[0]['arm']==state['binary_sha256']
            continue
        obj=record(z.inputs,f'{stem}.txt',z.solver,z.official_bin/'vis',root)
        if z.save_output:(out/f'solution-{stem}.out').write_bytes((root/'out.txt').read_bytes())
        scratch=out/f'.{stem}.new'
        with scratch.open('w',newline='') as h:
            d=csv.DictWriter(h,fieldnames=fields,lineterminator='\n');d.writeheader()
            d.writerow(dict(index=j,seed=seeds[j],arm=state['binary_sha256'],**obj))
            h.flush();os.fsync(h.fileno())
        scratch.rename(f)
        if j%40<z.workers:print(z.worker,j,obj['score'],flush=True)
