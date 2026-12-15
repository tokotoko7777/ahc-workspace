#!/usr/bin/env python3
"""Serial paired assessment with official Rust and independent earliest-visit Manhattan rings."""
import argparse
import csv
import hashlib
from math import isqrt
from pathlib import Path
import subprocess
import tempfile
import time
from collections import defaultdict


def replay(data,out):
    n,m,*pairs=map(int,data.split())
    targets=list(zip(pairs[::2],pairs[1::2],strict=True))
    rows=[list(map(int,line.split())) for line in out.splitlines()]
    size=n*n
    assert len(targets)==len(set(targets))==size and len(rows)==size+m
    steps=rows[:m]
    assert all(len(row)==2 and all(0<=v<n for v in row) for row in steps)
    first=[[size]*n for _ in range(n)]
    y=x=0
    hits=0
    for t,item in enumerate(rows[m:]):
        assert len(item)==1 and 0<=item[0]<m
        dy,dx=steps[item[0]]
        y,x=(y+dy)%n,(x+dx)%n
        if first[y][x]==size:
            first[y][x]=t
            hits+=1
    danger=0
    for t,(a,b) in enumerate(targets):
        for dist in range(2*n-1):
            for y in range(max(0,a-dist),min(n,a+dist+1)):
                off=dist-abs(a-y)
                if (0<=b-off<n and first[y][b-off]<=t) or (0<=b+off<n and first[y][b+off]<=t):
                    break
            else:
                continue
            danger+=isqrt(dist*dist*(t+1))
            break
        else:
            raise AssertionError('no placed source')
    value=10**6*n**3
    return (2*value+danger+1)//(2*(danger+1)),danger,hits


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('tool',type=Path,help='directory containing official gen and vis binaries')
    p.add_argument('output',type=Path)
    p.add_argument('split',choices=('fixed','dev','held','full','distributed'))
    p.add_argument('name_binary',nargs='+')
    p.add_argument('--inputs',type=Path,help='official distributed in/ directory')
    p.add_argument('--require-equal',action='store_true')
    p.add_argument('--start',type=int,default=0)
    p.add_argument('--stop',type=int)
    a=p.parse_args()
    arms=dict(i.split('=',1) for i in a.name_binary)
    counts={'fixed':12,'dev':16,'held':24,'full':12,'distributed':100}
    split_by={'fixed':70121200,'dev':70121500,'held':70121900,'full':70122100,'distributed':0}
    seeds=list(range(split_by[a.split],split_by[a.split]+counts[a.split]))
    tools=a.tool.resolve()
    a.output.parent.mkdir(parents=True,exist_ok=True)
    with tempfile.TemporaryDirectory() as td,a.output.open('w',newline='') as f:
        tmp=Path(td)
        if a.split=='distributed':
            assert a.inputs is not None
            idir=a.inputs.resolve()
        else:
            idir=tmp/'in'
            seedfile=tmp/'seeds.txt';seedfile.write_text(''.join(f'{seed}\n' for seed in seeds))
            subprocess.run([tools/'gen',seedfile],cwd=tmp,check=True,capture_output=True)
        fields=('split','seed','arm','score','danger','coverage','seconds','sha_out','input_sha',
                'initial','rollout','windows','proposals','kept','indexed','probes','outside_rings','exact_checks','elapsed_us')
        w=csv.DictWriter(f,fieldnames=fields,lineterminator='\n');w.writeheader()
        for idx,seed in enumerate(seeds):
            if idx<a.start or (a.stop is not None and idx>=a.stop):
                continue
            inp=idir/f'{idx:04d}.txt';data=inp.read_bytes()
            outs=[];stats=[]
            initial=[]
            for name,program in list(arms.items())[::1 if idx%2==0 else -1]:
                t0=time.perf_counter()
                r=subprocess.run([Path(program).resolve()],input=data,check=True,capture_output=True,timeout=8)
                seconds=time.perf_counter()-t0
                score,danger,cov=replay(data,r.stdout)
                detail=dict(item.split('=') for item in r.stderr.decode().strip().split())
                assert not detail or int(detail['danger'])==danger,detail
                assert seconds<2.0,(name,idx,seconds)
                if 'initial' in detail:
                    initial.append(detail['initial'])
                if a.require_equal:
                    outs.append(r.stdout)
                    stats.append(tuple(detail[k] for k in ('initial','danger','windows','proposals','kept')))
                answer=tmp/'answer.txt';answer.write_bytes(r.stdout)
                official=subprocess.run([tools/'vis',inp,answer],cwd=tmp,capture_output=True,check=True,timeout=8)
                assert official.stdout.strip()==f'Score = {score}'.encode(),official.stdout
                w.writerow(dict(detail,split=a.split,seed=seed,arm=name,score=score,danger=danger,coverage=cov,
                                seconds=f'{seconds:.6f}',sha_out=hashlib.sha256(r.stdout).hexdigest(),
                                input_sha=hashlib.sha256(data).hexdigest()))
                f.flush()
            assert len(set(initial))<=1,(seed,initial)
            assert not a.require_equal or len(set(outs))==len(set(stats))==1,(seed,stats)
            print(a.split,seed,'OK',flush=True)


if __name__=='__main__':
    main()

