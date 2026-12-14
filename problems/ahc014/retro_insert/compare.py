#!/usr/bin/env python3
"""AHC014 serial evaluator, with independent unit-segment and time-order checks."""
import argparse
from collections import defaultdict
import csv
import os
from pathlib import Path
import re
import resource
import statistics
import subprocess
import tempfile
import time


def output_rects(output):
    flat = list(map(int, output.split()))
    if not flat or flat[0] < 0 or len(flat) != 1+8*flat[0]:
        raise ValueError('invalid number of rectangles')
    return [tuple(flat[j:j+8]) for j in range(1, len(flat), 8)]


def replay(data, output):
    stuff = list(map(int, data.split()))
    if len(stuff)<2 or len(stuff) != 2+2*stuff[1]:
        raise ValueError('truncated input')
    n,m = stuff[:2]
    marks = set(zip(stuff[2::2], stuff[3::2]))
    if len(marks) != m:
        raise ValueError('duplicate input point')
    used = set()
    rows = output_rects(output)
    for j, coords in enumerate(rows):
        corners = [tuple(coords[i:i+2]) for i in range(0, 8, 2)]
        p,a,b,c = corners
        if len(set(corners)) != 4 or any(not (0<=x<n and 0<=y<n) for x,y in corners):
            raise ValueError(f'operation {j}: bad vertex')
        if p in marks or any(q not in marks for q in (a,b,c)):
            raise ValueError(f'operation {j}: mark timing')
        u,v = (a[0]-p[0],a[1]-p[1]), (c[0]-p[0],c[1]-p[1])
        if u[0]*v[0]+u[1]*v[1] or b != (p[0]+u[0]+v[0],p[1]+u[1]+v[1]):
            raise ValueError(f'operation {j}: not a rectangle')
        for (x,y),(xx,yy) in zip(corners,corners[1:]+corners[:1]):
            dx,dy=xx-x,yy-y
            length=max(abs(dx),abs(dy))
            if not length or (abs(dx) not in (0,length)) or (abs(dy) not in (0,length)):
                raise ValueError(f'operation {j}: wrong slope')
            di,dj=dx//length,dy//length
            for i in range(length):
                s=(x+di*i,y+dj*i)
                t=(s[0]+di,s[1]+dj)
                if i and s in marks:
                    raise ValueError(f'operation {j}: blocked by existing dot {s}')
                key=tuple(sorted((s,t)))
                if key in used:
                    raise ValueError(f'operation {j}: positive-length overlap {key}')
                used.add(key)
        marks.add(p)
    mid=(n-1)//2
    def w(x,y): return (x-mid)**2+(y-mid)**2+1
    weight=sum(w(x,y) for x,y in marks)
    all_weight=sum(w(x,y) for x in range(n) for y in range(n))
    numerator=1_000_000*n*n*weight
    denom=m*all_weight
    return dict(n=n,m=m,score=(2*numerator+denom)//(2*denom),weight=weight,moves=len(rows),
                occupied_edges=len(used))


def retained(old, new):
    old=output_rects(old)
    match=iter(old)
    next_op=next(match,None)
    for op in output_rects(new):
        if op == next_op:
            next_op=next(match,None)
    return next_op is None


def usage():
    c=resource.getrusage(resource.RUSAGE_CHILDREN)
    return c.ru_utime+c.ru_stime


def measure(args):
    if args.cpu is not None:
        os.sched_setaffinity(0,{args.cpu})
    vis=args.vis.resolve()
    seeds=list(map(int,args.seeds.read_text().split()))
    arms={}
    if args.frozen:
        arms['frozen']=None
    for arm in args.arm:
        name,cmd=arm.split('=',1)
        arms[name]=Path(cmd).resolve()
    rows=[]
    with tempfile.TemporaryDirectory(prefix='ahc014-vis-') as d:
        tmp=Path(d)
        actual=tmp/'out.txt'
        for case,seed in enumerate(seeds):
            path=(args.inputs/f'{case:04}.txt').resolve()
            inp=path.read_bytes()
            frozen=(args.frozen/f'{case:04}.txt').read_bytes() if args.frozen else None
            order=list(arms)
            order=order[case%len(order):]+order[:case%len(order)]
            for name in order:
                diag={}
                if name=='frozen':
                    out=frozen;cpu=wall=None
                else:
                    cmd=[arms[name],name] if args.frozen else [arms[name]]
                    c0=usage()
                    t0=time.perf_counter()
                    run=subprocess.run(cmd,input=inp if frozen is None else inp+b'\n'+frozen,
                                       capture_output=True,check=True,timeout=6)
                    wall=time.perf_counter()-t0
                    cpu=usage()-c0
                    out=run.stdout
                    first=(run.stderr.splitlines() or [b''])[0]
                    diag={k.decode():int(v) for k,v in re.findall(rb'([a-z_0-9]+)=(-?[0-9]+)',first)}
                    if frozen is not None and not retained(frozen,out):
                        raise ValueError(f'{seed} {name}: erased or reordered old rectangles')
                independent=replay(inp,out)
                if 'weight' in diag and diag.pop('weight')!=independent['weight']:
                    raise ValueError((seed,name,'solver bad weight'))
                actual.write_bytes(out)
                official=subprocess.run([vis,path,actual],cwd=tmp,text=True,check=True,
                                        capture_output=True).stdout.strip()
                if official!=f"Score = {independent['score']}":
                    raise ValueError((seed,name,'scorer mismatch',official,independent))
                row=dict(seed=seed,arm=name,wall=f'{wall:.6f}' if wall is not None else '',
                         cpu=f'{cpu:.6f}' if cpu is not None else '', **independent,**diag)
                rows.append(row)
                if args.save:
                    folder=args.save/name
                    folder.mkdir(parents=True,exist_ok=True)
                    (folder/f'{case:04}.txt').write_bytes(out)
                print(seed,name,independent['score'],independent['moves'],row['wall'],
                      diag if args.frozen else '',flush=True)
    rows.sort(key=lambda v:(seeds.index(v['seed']),list(arms).index(v['arm'])))
    keys=list(dict.fromkeys(k for row in rows for k in row))
    with args.out.open('w',newline='') as f:
        writer=csv.DictWriter(f,fieldnames=keys);writer.writeheader();writer.writerows(rows)
    base=next(iter(arms))
    by_arm=defaultdict(dict)
    for row in rows: by_arm[row['arm']][row['seed']]=row
    for a,group in by_arm.items():
        delta=[r['score']-by_arm[base][s]['score'] for s,r in group.items()]
        timings=[float(r['wall']) for r in group.values() if r['wall']]
        print('summary',a,'cases',len(group),'score',sum(r['score'] for r in group.values()),
              'moves',sum(r['moves'] for r in group.values()),'W/T/L',
              [sum((x>0)-(x<0)==k for x in delta) for k in (1,0,-1)],
              'max wall',max(timings) if timings else 'n/a')


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--cpu',type=int)
    p.add_argument('--vis',type=Path,required=True)
    p.add_argument('--seeds',type=Path,required=True)
    p.add_argument('--inputs',type=Path,required=True)
    p.add_argument('--out',type=Path,required=True)
    p.add_argument('--arm',action='append',required=True)
    p.add_argument('--frozen',type=Path)
    p.add_argument('--save',type=Path)
    measure(p.parse_args())

