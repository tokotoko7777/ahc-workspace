#!/usr/bin/env python3
import csv,argparse
from pathlib import Path
from benchmark import evaluate,sha
def main():
    p=argparse.ArgumentParser()
    for k in ('tester','cases','meta','out'):p.add_argument(k,type=Path)
    p.add_argument('arm',nargs='+')
    p.add_argument('--shards',type=int,default=1);p.add_argument('--shard',type=int,default=0)
    p.add_argument('--start',type=int,default=0);p.add_argument('--stop',type=int,default=100000)
    p.add_argument('--resume',action='store_true')
    a=p.parse_args()
    done=set()
    if a.resume and a.out.exists():
        for r in csv.DictReader(a.out.open()):
            z=(r['case'],r['arm']);assert z not in done;done.add(z)
    arms=[(k,Path(exe).resolve()) for k,exe in (x.split('=',1) for x in a.arm)]
    names='case seed M U arm score wall moves input_sha diag'.split()
    with a.out.open('a' if done else 'w',newline='') as f:
        w=csv.DictWriter(f,fieldnames=names,lineterminator='\n')
        if not done:w.writeheader()
        for i,row in enumerate(csv.DictReader(a.meta.open())):
            if i<a.start or i>=a.stop or i%a.shards!=a.shard:continue
            inp=(a.cases/(row['file']+'.txt')).resolve()
            n,m,t,u=map(int,inp.read_bytes().splitlines()[0].split())
            assert (n,m,t,u)==(10,int(row['M']),100,int(row['U']))
            h=sha(inp)
            for k,exe in arms[::(1 if i%2==0 else -1)]:
                if (row['file'],k) in done:continue
                q=evaluate(inp,a.tester.resolve(),exe)
                w.writerow(dict(**q,case=row['file'],seed=row['seed'],M=m,U=u,input_sha=h,arm=k))
                f.flush()
            if i%60<a.shards:print(i,'OK',flush=True)
if __name__=='__main__':main()
