#!/usr/bin/env python3
"""Check sheet visibility, post-removal depths, display and official order count."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import subprocess
import time


def replay(data, answer):
    words=data.split()
    n,k,p,r=map(int,words[:4])
    catalogue=[int(x,2) for x in words[4:4+p]]
    orders=list(map(int,words[4+p:]))
    if len(orders)!=r: raise ValueError("wrong input order count")
    out=iter(answer.split())
    sheets=[]
    for _ in range(k):
        s=next(out)
        if len(s)!=n or set(s)-set(b"01."): raise ValueError("invalid sheet")
        sheets.append((int(s.replace(b"0",b"1").replace(b".",b"0"),2),
                       int(s.replace(b".",b"0"),2)))
    order=list(range(k))
    turns=errors=0
    full=(1<<n)-1
    for i in orders:
        count=int(next(out))
        if not 0<=count<=2*k: raise ValueError("operations per order exceeded")
        turns+=count
        for _ in range(count):
            sheet,d=int(next(out)),int(next(out))
            if not (0<=sheet<k and 0<=d<k): raise ValueError("move or depth out of bounds")
            covered=0
            target=order.index(sheet)
            for j in range(target):
                covered|=sheets[order[j]][0]
                if covered==full: break
            if sheets[sheet][0]&~covered==0: raise ValueError("sheet is not visible")
            order.insert(d,order.pop(target))
        color=covered=0
        for idx in order:
            ink,actual=sheets[idx]
            color|=actual&~covered
            covered|=ink
            if covered==full: break
        errors+=color!=catalogue[i]
    if next(out,None) is not None: raise ValueError("extra output")
    return {"score":moves_cost(turns,errors,k),"turns":turns,"errors":errors}


def moves_cost(turns,errors,k):
    return turns+2*k*errors

def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


import argparse,csv,hashlib,re,subprocess,tempfile,time
from pathlib import Path

FIELDS='seed arm score turns errors seconds input_sha output_sha metrics'.split()

def run_case(input_file,seed,name,solver,judge):
    data=input_file.read_bytes()
    start=time.monotonic()
    result=subprocess.run([judge,solver],input=data,capture_output=True,check=True,timeout=2.7)
    wall=time.monotonic()-start
    assert wall<2,(input_file,name,wall,result.stderr[-1000:])
    check=replay(data,result.stdout)
    official=re.findall(rb"^Score = (\d+)$",result.stderr,re.M)
    own=re.findall(rb"^Raw score = (\d+)",result.stderr,re.M)
    assert official==own==[str(check["score"]).encode()],(seed,name,check,result.stderr[-1500:])
    assert not check["errors"]
    return dict(**check,seconds=f'{wall:.6f}',seed=seed,arm=name,
               input_sha=hashlib.sha256(data).hexdigest(),output_sha=hashlib.sha256(result.stdout).hexdigest(),
               metrics=result.stderr.decode().strip().replace('\n','; '))

def main():
    p=argparse.ArgumentParser(description='Official interactive and independent raster/move replay.')
    p.add_argument('tools',type=Path)
    p.add_argument('csv',type=Path)
    p.add_argument('split',choices=('dev','pilot','held','full','distributed'))
    p.add_argument('name_binary',nargs='+')
    p.add_argument('--inputs',type=Path)
    p.add_argument('--start',type=int,default=0)
    p.add_argument('--stop',type=int)
    a=p.parse_args()
    t=a.tools.resolve()
    arms={k:Path(v).resolve() for k,v in (x.split('=',1) for x in a.name_binary)}
    offset,num={'dev':(74121500,16),'pilot':(74121700,12),'held':(74121900,24),'full':(74122100,12),
                'distributed':(0,100)}[a.split]
    seeds=list(range(offset,offset+num))
    with tempfile.TemporaryDirectory() as tmp,a.csv.open('w',newline='') as f:
        work=Path(tmp)
        if a.split=='distributed':
            inputs=a.inputs.resolve()
        else:
            ss=work/'seeds.txt';ss.write_text(''.join(f'{v}\n' for v in seeds))
            subprocess.run([t/'gen',ss],cwd=work,check=True,capture_output=True)
            inputs=work/'in'
        w=csv.DictWriter(f,fieldnames=FIELDS,lineterminator='\n');w.writeheader()
        for i,s in enumerate(seeds):
            if i<a.start or (a.stop is not None and i>=a.stop):continue
            for name,b in list(arms.items())[::1 if i%2==0 else -1]:
                row=run_case(inputs/f'{i:04}.txt',s,name,b,t/'tester')
                w.writerow(row);f.flush()
            print(a.split,s,'OK',flush=True)

if __name__=='__main__':main()

