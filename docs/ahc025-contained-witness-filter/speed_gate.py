#!/usr/bin/env python3
"""Stable prospective generator/check commands for the separate proof-only speed holdout."""
import argparse,csv,hashlib,re,subprocess,sys
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument('tools',type=Path)
p.add_argument('exclude',type=Path)
p.add_argument('before',type=Path)
p.add_argument('after',type=Path)
p.add_argument('out',type=Path)
p.add_argument('--core',type=int,default=1)
p.add_argument('--prepare-only',action='store_true')
a=p.parse_args()
here=Path(__file__).resolve().parent
a.out.mkdir(exist_ok=True,parents=True)
source=(here/'cohorts.py').read_text()
old='ahc025-common-weighing-basis-20261216-v1'
assert source.count(old)==1
run=a.out/'speed_cohorts.py'
run.write_text(source.replace(old,'ahc025-speed-only-proof-filter-20261216-v1'))
hashes=set(); seeds=set()
for phase in ('balanced-held','natural-held','stress','high-guard'):
    root=a.out/'inputs'
    if not (root/(phase+'.csv')).exists():
        subprocess.run([sys.executable,'-B',str(run),str(a.tools/'target/release/gen'),str(a.exclude),str(root),phase],check=True)
    metadata=root/(phase+'.csv')
    for x in csv.DictReader(metadata.open()):
        assert x['seed'] not in seeds;seeds.add(x['seed'])
        assert x['input_sha256'] not in hashes;hashes.add(x['input_sha256'])
        path=root/phase/(x['file']+'.txt')
        assert hashlib.sha256(path.read_bytes()).hexdigest()==x['input_sha256']
    if not a.prepare_only:
        subprocess.run(['taskset','-c',str(a.core),sys.executable,'-B',str(here/'paired.py'),str(a.tools),str(root/phase),str(metadata),
                        str(a.out/(phase+'.csv')),f'old={a.before}',f'fast={a.after}','--resume'],check=True)
if not a.prepare_only:
    n=0; maxwall={'old':0,'fast':0};cpu={'old':0,'fast':0}; changed=[];by={}
    for f in ('balanced-held','natural-held','stress','high-guard'):
        pairs={}
        for r in csv.DictReader((a.out/(f+'.csv')).open()):
            pairs.setdefault(r['file'],{})[r['arm']]=r
            v=float(r['sec']);maxwall[r['arm']]=max(maxwall[r['arm']],v)
            cpu[r['arm']]+=v
        for k,row in pairs.items():
            n+=1;x,y=row['old'],row['fast'];assert x['input_sha256']==y['input_sha256']
            N,D,Q=map(int,[x['N'],x['D'],x['Q']])
            scope=3*N<=Q<10*N and 3<=D<=7
            by[scope]=by.get(scope,0)+1
            if x['score']!=y['score'] or x['output_sha256']!=y['output_sha256']:
                changed.append((f,k,N,D,Q,x['score'],y['score'],x['sec'],y['sec'],scope))
    assert n==len(hashes)==len(seeds)==366
    assert maxwall['fast'] <1.80
    print('cases',n,'scope',by,'maxwall',maxwall,'sum wall',cpu,'changed',changed)
    assert not changed,changed
