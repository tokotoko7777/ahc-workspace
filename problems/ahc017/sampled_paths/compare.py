#!/usr/bin/env python3
"""Time solvers serially, then check every output by official and independent APSP."""
import argparse
from concurrent.futures import ThreadPoolExecutor
import csv
from hashlib import sha256
import os
from pathlib import Path
import re
import resource
import statistics
import subprocess
import tempfile
import time

def fingerprint(days):
    h=1469598103934665603
    for d in days:h=((h^d)*1099511628211)&((1<<64)-1)
    return h

def validate(data,answer):
    n,m,d,k=map(int,data.splitlines()[0].split())
    vals=list(map(int,answer.split()))
    assert len(vals)==m
    load=[0]*d
    for j in vals:
        assert 1<=j<=d
        load[j-1]+=1
    assert max(load)<=k
    return dict(n=n,m=m,d=d,k=k,min_load=min(load),max_load=max(load)),vals

def cpu_seconds():
    r=resource.getrusage(resource.RUSAGE_CHILDREN)
    return r.ru_utime+r.ru_stime

def solve(args):
    arms=dict((a,Path(b).resolve()) for a,b in (s.split('=',1) for s in args.arm))
    seeds=list(map(int,args.seeds.read_text().split()))
    affinity=os.sched_getaffinity(0)
    if args.cpu is not None:os.sched_setaffinity(0,{args.cpu})
    jobs=[]
    args.outputs.mkdir(parents=True,exist_ok=True)
    for i,seed in enumerate(seeds):
        inp=(args.inputs/f'{i:04}.txt').resolve()
        data=inp.read_bytes()
        variants=list(arms);variants=variants[i%len(arms):]+variants[:i%len(arms)]
        warm=set()
        for label in variants:
            t0=time.perf_counter();c0=cpu_seconds()
            a=subprocess.run([arms[label]],input=data,capture_output=True,check=True,timeout=6)
            wall=time.perf_counter()-t0;cpu=cpu_seconds()-c0
            if wall>=6:raise TimeoutError((seed,label,wall))
            f,x=validate(data,a.stdout)
            diag={k.decode():int(v) for k,v in re.findall(rb'([a-z0-9_]+)=(-?[0-9]+)',a.stderr)}
            if 'warm' in diag:warm.add(diag.pop('warm'))
            if label=='archive':warm.add(fingerprint(x))
            source=args.outputs/label;source.mkdir(parents=True,exist_ok=True)
            out=(source/f'{i:04}.txt').resolve();out.write_bytes(a.stdout)
            row=dict(seed=seed,arm=label,wall=f'{wall:.6f}',cpu=f'{cpu:.6f}',output_sha=sha256(a.stdout).hexdigest(),**f,**diag)
            jobs.append((inp,out,row))
            print(seed,label,'solve',row['wall'],diag.get('proposals',''),diag.get('fallback',''),flush=True)
        if len(warm)>1:raise ValueError((seed,'different warm schedules',warm))
    os.sched_setaffinity(0,affinity)
    vis=args.vis.resolve();oracle=args.oracle.resolve()
    def check(j):
        inp,out,row=j
        with tempfile.TemporaryDirectory(prefix='ahc017-vis-') as tmp:
            raw=subprocess.run([oracle,inp,out],capture_output=True,text=True,check=True,timeout=90).stdout
            s,dis=map(int,raw.split())
            r=subprocess.run([vis,inp,out],cwd=tmp,capture_output=True,text=True,check=True,timeout=90).stdout.strip()
        if r!=f'Score = {s}':raise ValueError((row['seed'],row['arm'],s,r))
        print(row['seed'],row['arm'],'verified',s,dis,flush=True)
        return dict(**row,score=s,disconnected=dis)
    with ThreadPoolExecutor(max_workers=args.audit_workers) as executor:
        rows=list(executor.map(check,jobs))
    rows.sort(key=lambda r:(seeds.index(r['seed']),list(arms).index(r['arm'])))
    columns=list(dict.fromkeys(k for row in rows for k in row))
    with args.out.open('w',newline='') as f:
        w=csv.DictWriter(f,fieldnames=columns);w.writeheader();w.writerows(rows)
    for name in arms:
        group=[r for r in rows if r['arm']==name]
        print('summary',name,len(group),sum(r['score'] for r in group),'max',max(r['wall'] for r in group),
              'median CPU',statistics.median(float(r['cpu']) for r in group),
              'disconnected',sum(r['disconnected'] for r in group),flush=True)

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    for name in ('vis','oracle','seeds','inputs','outputs','out'):
        p.add_argument('--'+name,type=Path,required=True)
    p.add_argument('--cpu',type=int)
    p.add_argument('--audit-workers',type=int,default=3)
    p.add_argument('--arm',action='append',required=True)
    solve(p.parse_args())

