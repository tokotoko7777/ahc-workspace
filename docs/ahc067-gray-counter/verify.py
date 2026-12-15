#!/usr/bin/env python3
"""Run legal maze outputs through independent full-state BFS and official Rust."""
import argparse,csv,hashlib,re,subprocess as sp,tempfile,time
from pathlib import Path
def main():
    q=argparse.ArgumentParser()
    q.add_argument('vis',type=Path);q.add_argument('checker',type=Path)
    q.add_argument('inputs',type=Path);q.add_argument('seeds',type=Path);q.add_argument('report',type=Path)
    q.add_argument('arms',nargs='+',type=Path);q.add_argument('--cpu',type=int,default=7)
    a=q.parse_args()
    cols='seed file input_sha output_sha arm steps score elapsed_ms before bits plans changes failed'.split()
    vis=a.vis.resolve();checker=a.checker.resolve();arms=[b.resolve() for b in a.arms]
    with tempfile.TemporaryDirectory() as d,a.report.open('w',newline='') as f:
      o=Path(d)/'answer.txt'
      w=csv.DictWriter(f,fieldnames=cols);w.writeheader()
      for i,seed in enumerate(a.seeds.read_text().split()):
        case=(a.inputs/f'{i:04}.txt').resolve();x=case.read_bytes()
        for arm in arms[i%len(arms):]+arms[:i%len(arms)]:
           t=time.monotonic()
           r=sp.run(['taskset','-c',str(a.cpu),str(arm)],input=x,capture_output=True,check=True,timeout=2)
           ms=(time.monotonic()-t)*1000;xhash=hashlib.sha256(x).hexdigest();ohash=hashlib.sha256(r.stdout).hexdigest()
           o.write_bytes(r.stdout)
           steps,sc=map(int,sp.check_output([checker,case,o],cwd=d).split())
           official=sp.check_output([vis,case,o],cwd=d,timeout=8).decode().strip()
           assert steps>0 and official==f'Score = {sc}' and ms<2000
           log=r.stderr.decode()
           predicted=re.search(r'Steps = (\d+)',log)
           assert predicted and int(predicted[1])==steps
           w.writerow(dict({k:int(v) for k,v in re.findall(r'(\w+)=(-?\d+)',log) if k in cols},seed=seed,file=case.stem,
                           input_sha=xhash,output_sha=ohash,arm=arm.name,steps=steps,score=sc,elapsed_ms=f'{ms:.3f}'))
        f.flush()
        if i%4==3:print(f'{a.report.name}: {i+1} cases',flush=True)
if __name__=='__main__':main()
