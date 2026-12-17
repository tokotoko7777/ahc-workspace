#!/usr/bin/env python3
"""Run only placement on the 8 public development inputs."""
import argparse
import csv
import hashlib
from pathlib import Path
import subprocess
import time

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('root',type=Path)
    p.add_argument('binary',type=Path)
    p.add_argument('output',type=Path)
    a=p.parse_args()
    a.output.mkdir()
    with (a.root/'manifest.csv').open() as mf,(a.output/'summary.csv').open('x') as f:
        w=None
        for r in csv.DictReader(mf):
            name=r['file']
            take=a.root/'public'/(name+'.txt')
            raw=take.read_bytes()
            assert hashlib.sha256(raw).hexdigest()==r['public_sha256']
            start=time.monotonic()
            e=subprocess.run([a.binary.resolve()],input=raw,capture_output=True,timeout=8,check=True)
            elapsed=time.monotonic()-start
            lines=e.stdout.decode().splitlines()
            l,n,s,d,dim=map(int,lines[0].split())
            assert (l,n,s)==tuple(int(r[k]) for k in ('L','N','S')) and len(lines)==1+dim+l
            board=[list(map(int,x.split())) for x in lines[1+dim:]]
            assert all(len(x)==l and min(x)>=0 and max(x)<=1000 for x in board)
            energy=sum((board[y][x]-board[(y+1)%l][x])**2+(board[y][x]-board[y][(x+1)%l])**2
                       for x in range(l) for y in range(l))
            trace=e.stderr.decode().splitlines()
            _,status,edges,guards,old,field,scaled,weak,debt,dip_us=next(t.split() for t in trace if t.startswith('DIP '))
            assert energy==int(field if status=='4' else old)
            data=dict(case=name,L=l,N=n,S=s,status=status,edges=edges,guards=guards,
                    old=old,energy=energy,scale=scaled,weak_ratio=weak,debt_ratio=debt,
                    dip_us=dip_us,wall_s=elapsed,
                    sha256=hashlib.sha256(e.stdout).hexdigest())
            if status!='4':
                assert data['sha256']==r['layout_sha256'],data
            if w is None:
                w=csv.DictWriter(f,list(data),lineterminator='\n')
                w.writeheader()
            w.writerow(data)
            f.flush()
            (a.output/f'{name}.out').write_bytes(e.stdout)
            (a.output/f'{name}.err').write_bytes(e.stderr)
            print(data,flush=True)
if __name__=='__main__':main()
