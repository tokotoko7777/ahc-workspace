#!/usr/bin/env python3
"""Independent conveyor layout and box rotation replay."""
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
    import math
    r,*board=map(int,inp.split());n=r*r
    assert r==20 and sorted(board)==list(range(n))
    it=iter(map(int,out.split()))
    m=next(it);assert 0<=m<=n
    belts=[]
    occupied=[0]*n
    for _ in range(m):
        length=next(it);assert 2<=length<=n
        ij=[(next(it),next(it)) for _ in range(length)]
        assert len(set(ij))==length
        belt=[]
        for k,(a,b) in enumerate(ij):
            assert 0<=a<r and 0<=b<r
            at=a*r+b
            c,d=ij[(k+1)%length]
            assert abs(a-c)+abs(b-d)==1
            occupied[at]+=1;assert occupied[at]<=2
            belt.append(at)
        belts.append(belt)
    t=next(it);assert 0<=t<=100000
    door=r//2;label=0
    if board[door]==0:board[door]=-1;label=1
    for _ in range(t):
        k,d=next(it),next(it)
        assert 0<=k<m and d in (-1,1)
        belt=belts[k]
        values=[board[x] for x in belt]
        for pos,val in zip(belt,values[-d:]+values[:-d]):board[pos]=val
        if board[door]==label:board[door]=-1;label+=1
    assert next(it,None) is None
    assert sorted(v for v in board if v>=0)==list(range(label,n))
    score=(1000000+math.floor(1000000*math.log2(100000/t)+0.5)) if label==n else math.floor(1000000*label/n+0.5)
    return score,t,label,label==n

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
    fields='seed sha256 outputs_sha256 arm turns score moves complete elapsed_ms common random beam method profile fixed_raw'.split()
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
          if 'Turns = ' in o.stderr.decode(): assert int(o.stderr.decode().split('Turns = ')[1].split()[0])==turns
          w.writerow(dict(log,seed=seed,sha256=hashlib.sha256(data).hexdigest(),
            outputs_sha256=hashlib.sha256(o.stdout).hexdigest(),arm=arm.name,turns=turns,score=score,moves=moves,
            complete=int(complete),elapsed_ms=f'{ms:.3f}'))
        f.flush()
        if k%4==3: print(f'{a.result.name}: {k+1} cases',flush=True)
if __name__=='__main__':main()
