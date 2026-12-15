#!/usr/bin/env python3
"""Compare interactive solver transcripts with official and independent exact scoring."""
import argparse,csv,hashlib,re,subprocess as sp,time
from pathlib import Path
from benchmark import replay

KEYS='seed file arm score moved accepted wall internal_diff tested inspected paired timeout_turns input_sha protocol'.split()

def checked(case, seed, tester, solver, cpu=None, fast=None, also_python=False):
    x=case.read_bytes()
    cmd=([str(tester),str(solver)] if cpu is None else ['taskset','-c',str(cpu),str(tester),str(solver)])
    t=time.monotonic()
    r=sp.run(cmd,input=x,capture_output=True,check=True,timeout=2)
    wall=time.monotonic()-t
    assert wall<2
    if fast is not None:
        a=sp.run([fast,case],input=r.stdout,capture_output=True,check=True,timeout=2)
        k,m,h=map(int,a.stdout.split()); q=dict(score=k,moved=m,accepted=h)
        if also_python: assert q==replay(x,r.stdout)
    else:q=replay(x,r.stdout)
    own=re.findall(rb'^Raw score = (\d+)$',r.stderr,re.M)
    off=re.findall(rb'^Score = (\d+)$',r.stderr,re.M)
    assert len(own)==len(off)==1 and q['score']==int(off[0]),(q,r.stderr[-2000:])
    log={k.decode():int(v) for k,v in re.findall(rb'(\w+)=(\d+)',r.stderr) if k.decode() in KEYS}
    if 'accepted'in log:assert q['accepted']==log['accepted']
    return dict(log,**q,seed=seed,file=case.stem,arm=solver.name,wall=f'{wall:.6f}',internal_diff=int(own[0])-q['score'],
        input_sha=hashlib.sha256(x).hexdigest(),protocol=hashlib.sha256(r.stdout).hexdigest())
def main():
    p=argparse.ArgumentParser()
    for k in ('tester','cases','seeds','output'):p.add_argument(k,type=Path)
    p.add_argument('arms',nargs='+',type=Path);p.add_argument('--cpu',type=int,default=7)
    a=p.parse_args();arms=[x.resolve() for x in a.arms]
    with a.output.open('w',newline='') as f:
      w=csv.DictWriter(f,fieldnames=KEYS);w.writeheader()
      for k,seed in enumerate(a.seeds.read_text().split()):
         for arm in arms[k%len(arms):]+arms[:k%len(arms)]:
            w.writerow(checked((a.cases/f'{k:04d}.txt').resolve(),seed,a.tester.resolve(),arm,a.cpu))
         f.flush()
         if k%4==3:print(f'{a.output.name}: {k+1} cases',flush=True)
if __name__=='__main__':main()
