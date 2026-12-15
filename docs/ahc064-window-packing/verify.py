#!/usr/bin/env python3
"""Independent capacity, non-crossing, and railcar-order replay."""
import argparse,re
from collections import deque
from pathlib import Path
import subprocess as sp
import tempfile,time
import hashlib,csv,statistics as st

def official(vis,inp,out,path):
    r=sp.run([str(vis),str(inp),str(out)],cwd=path,capture_output=True,text=True,check=True)
    m=re.fullmatch(r'\s*Score\s*=\s*(\d+)\s*',r.stdout)
    if m is None: raise RuntimeError((r.stdout,r.stderr))
    return int(m[1])

def independent(inp,out):
    r,*cells=map(int,inp.split()); assert r==10 and sorted(cells)==list(range(100))
    dep=[deque(cells[i*10:i*10+10]) for i in range(r)]
    side=[deque() for _ in range(r)]
    it=iter(map(int,out.split()));t=next(it); assert 0<=t<=4000
    n=0
    for _ in range(t):
        k=next(it);assert 1<=k<=r;n+=k
        group=[tuple(next(it) for _ in range(4)) for _ in range(k)]
        group.sort(key=lambda op:op[1])
        last=(-1,-1)
        for typ,i,j,b in group:
            assert 0<=i<r and 0<=j<r and b>0 and i>last[0] and j>last[1]
            last=(i,j)
            if typ==0:
                assert len(dep[i])>=b and len(side[j])+b<=20
                for _ in range(b):side[j].appendleft(dep[i].pop())
            elif typ==1:
                assert len(side[j])>=b and len(dep[i])+b<=15
                for _ in range(b):dep[i].append(side[j].popleft())
            else:raise AssertionError(typ)
    assert next(it,None) is None
    complete=all(list(x)==list(range(i*10,i*10+10)) for i,x in enumerate(dep))
    assert sorted(v for x in dep+side for v in x)==list(range(100))
    partial=sum((v//10==i)+9*(v==i*10+j) for i,xx in enumerate(dep) for j,v in enumerate(xx))
    return (4000+100*r-t if complete else partial),t,n,complete

def main():
    p=argparse.ArgumentParser()
    p.add_argument('vis',type=Path);p.add_argument('inputs',type=Path)
    p.add_argument('seeds',type=Path);p.add_argument('result',type=Path)
    p.add_argument('arms',nargs='+',type=Path)
    p.add_argument('--cpu',type=int,default=7);p.add_argument('--timeout',type=float,default=2.0)
    p.add_argument('--case-offset',type=int,default=0)
    a=p.parse_args()
    arms=a.arms
    vis=a.vis.resolve()
    fields='seed sha256 outputs_sha256 arm turns score moves complete elapsed_ms common traces repaired queries nodes local_saves trial mode'.split()
    with a.result.open('w',newline='') as f,tempfile.TemporaryDirectory() as d:
      w=csv.DictWriter(f,fieldnames=fields);w.writeheader()
      out=Path(d)/'current.txt'
      for k,seed in enumerate(a.seeds.read_text().split()):
        inp=(a.inputs/f'{k+a.case_offset:04d}.txt').resolve()
        data=inp.read_bytes()
        for arm in arms[k%len(arms):]+arms[:k%len(arms)]:
          t=time.monotonic()
          o=sp.run(['taskset','-c',str(a.cpu),str(arm.resolve())],input=data,capture_output=True,check=True,timeout=a.timeout)
          ms=1000*(time.monotonic()-t)
          out.write_bytes(o.stdout)
          score,turns,moves,complete=independent(data,o.stdout)
          assert complete and score==official(vis,inp,out,d)
          log={k:int(v) for k,v in re.findall(r'(\w+)=(-?\d+)',o.stderr.decode()) if k in fields}
          if 'turns'in log:assert log['turns']==turns
          w.writerow(dict(log,seed=seed,sha256=hashlib.sha256(data).hexdigest(),
            outputs_sha256=hashlib.sha256(o.stdout).hexdigest(),arm=arm.name,turns=turns,score=score,moves=moves,
            complete=int(complete),elapsed_ms=f'{ms:.3f}'))
        f.flush()
        if k%4==3: print(f'{a.result.name}: {k+1} cases',flush=True)
if __name__=='__main__':main()
