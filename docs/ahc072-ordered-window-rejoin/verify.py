"""Full independent somersault simulation and official score comparison."""
import argparse
import csv
import hashlib
from pathlib import Path
import re
import subprocess
import tempfile
import time


def replay(data,out,details=False):
    rows=data.splitlines()
    n,k=map(int,rows[0].split())
    assert len(rows)==n+1
    stacks=[[[] for _ in range(n)] for _ in range(n)]
    nests={}
    wall=set()
    for y,line in enumerate(rows[1:]):
        for x,c in enumerate(line):
            if c==35:
                wall.add((y,x))
            elif 65<=c<65+k:
                nests[y,x]=c-65
            elif 97<=c<97+k:
                stacks[y][x].append(c-97)
    count=sum(len(q) for row in stacks for q in row)
    cmds=out.splitlines()
    assert len(cmds)<=100000
    callbacks=long_jumps=mixed=split=0
    max_height=1
    directions={b'U':(-1,0),b'D':(1,0),b'L':(0,-1),b'R':(0,1)}
    for line in cmds:
        y,x,k,d,jump=line.split()
        y,x,k,jump=map(int,(y,x,k,jump))
        assert 0<=y<n and 0<=x<n and (y,x) not in wall
        base=stacks[y][x]
        assert 0<=k<len(base) and 1<=jump<=k+1
        dy,dx=directions[d]
        for i in range(1,jump+1):
            yy,xx=y+dy*i,x+dx*i
            assert 0<=yy<n and 0<=xx<n and (yy,xx) not in wall
        dest=stacks[yy][xx]
        assert len(dest)+len(base)-k<=8
        mixed+=len(set(base[k:]))>1
        home=nests.get((y,x),-1)
        split+=(k>=2 and home>=0 and all(c==home for c in base[:k]) and all(c!=home for c in base[k:]))
        dest.extend(reversed(base[k:]))
        del base[k:]
        max_height=max(max_height,len(dest))
        long_jumps+=jump>1
        for u,v,stack in [(y,x,base),(yy,xx,dest)]:
            goal=nests.get((u,v),-1)
            while stack and stack[-1]==goal:
                stack.pop()
                callbacks+=1
    remaining=sum(len(q) for row in stacks for q in row)
    assert callbacks==count and remaining==0
    a=len(cmds),count,long_jumps,max_height
    return (*a,mixed,split) if details else a


import argparse
import csv
import hashlib
from pathlib import Path
import re
import subprocess
import tempfile
import time

FIELDS=('file','seed','arm','score','slimes','long_jumps','max_height','seconds','sha_in','sha_out','metrics','mixed_flights','split_departure')

def run_case(inp,seed,arm,binary,vis,work):
    data=inp.read_bytes()
    begin=time.perf_counter()
    run=subprocess.run([binary],input=data,capture_output=True,timeout=2.6,check=True)
    elapsed=time.perf_counter()-begin
    score,done,jumps,height,mixed,split=replay(data,run.stdout,details=True)
    detail=dict(re.findall(rb'(\w+)=(-?\d+)',run.stderr))
    assert int(detail[b'moves'])==score and elapsed<2,run.stderr
    ans=Path(work)/'answer.txt';ans.write_bytes(run.stdout)
    judge=subprocess.run([vis,inp,ans,'--no-vis'],cwd=work,capture_output=True,check=True)
    assert judge.stdout.strip()==f'Score = {score}'.encode(),judge.stdout
    return dict(file=inp.stem,seed=seed,arm=arm,score=score,slimes=done,long_jumps=jumps,max_height=height,
                seconds=f'{elapsed:.6f}',sha_in=hashlib.sha256(data).hexdigest(),
                sha_out=hashlib.sha256(run.stdout).hexdigest(),metrics=run.stderr.decode().strip(),mixed_flights=mixed,split_departure=split)

def main():
    p=argparse.ArgumentParser(description="AHC072 paired official and independent tests")
    p.add_argument('tools',type=Path)
    p.add_argument('csv',type=Path)
    p.add_argument('split',choices=['dev','pilot','held','confirm','distributed'])
    p.add_argument('name_binary',nargs='+')
    p.add_argument('--inputs',type=Path)
    p.add_argument('--start',type=int,default=0)
    p.add_argument('--stop',type=int)
    a=p.parse_args()
    tools=a.tools.resolve()
    bs={k:Path(v).resolve() for k,v in (x.split('=',1) for x in a.name_binary)}
    offset,count={'dev':(72121500,16),'pilot':(72121600,16),'held':(72121900,24),
                  'confirm':(72122100,12),'distributed':(0,100)}[a.split]
    seeds=list(range(offset,offset+count))
    with tempfile.TemporaryDirectory() as td,a.csv.open('w',newline='') as f:
        work=Path(td)
        if a.split=='distributed':
            ip=a.inputs.resolve()
        else:
            sp=work/'seed.txt';sp.write_text(''.join(f'{v}\n' for v in seeds))
            subprocess.run([tools/'gen',sp],cwd=work,check=True,capture_output=True)
            ip=work/'in'
        w=csv.DictWriter(f,fieldnames=FIELDS,lineterminator='\n');w.writeheader()
        for i,seed in enumerate(seeds):
            if i<a.start or (a.stop is not None and i>=a.stop):continue
            for arm,bin in list(bs.items())[::1 if i%2==0 else -1]:
                w.writerow(run_case(ip/f'{i:04}.txt',seed,arm,bin,tools/'vis',work));f.flush()
            print(a.split,seed,'OK',flush=True)

if __name__=='__main__':main()

