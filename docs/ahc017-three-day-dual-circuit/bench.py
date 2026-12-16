#!/usr/bin/env python3
from pathlib import Path
import hashlib,json,subprocess,sys,csv,os,argparse,time,re,tempfile,resource
from cases import make
p=argparse.ArgumentParser()
for k in ('generator','vis','independent','original','excluded','work','csv'):p.add_argument(k,type=lambda s:Path(s).resolve())
p.add_argument('cohort',choices=['fixed','dev','devwide','holdout','confirm','stress'])
p.add_argument('count',type=int)
p.add_argument('arms',nargs='+')
p.add_argument('--mode',choices=['fixed','score','replay'],default='score')
p.add_argument('--repeat',type=int,default=1)
a=p.parse_args()
rows=make(a.generator,a.original,a.excluded,a.work,a.cohort,a.count)
arms=[(k,Path(v).resolve()) for k,v in [e.split('=',1) for e in a.arms]]
c=list(rows[0])+['arm','rep','out_sha','wall','cpu','score','disconnected','metrics']
with a.csv.open('w') as out,tempfile.TemporaryDirectory() as td:
    w=csv.DictWriter(out,fieldnames=c,lineterminator='\n');w.writeheader()
    for i,row in enumerate(rows):
        f=a.work/'in'/(row['file']+'.txt')
        raw=f.read_bytes()
        assert hashlib.sha256(raw).hexdigest()==row['input_sha']
        actual=[]
        for rep in range(a.repeat):
            period=len(arms)
            k=(i+rep)%period
            order=arms[k:]+arms[:k]
            if ((i+rep)//period)%2:order=order[::-1]
            for name,prog in order:
                t=time.monotonic()
                before=resource.getrusage(resource.RUSAGE_CHILDREN)
                sol=subprocess.run([prog],input=raw,capture_output=True,check=True,timeout=18)
                elapsed=time.monotonic()-t
                after=resource.getrusage(resource.RUSAGE_CHILDREN)
                cpu=(after.ru_utime+after.ru_stime)-(before.ru_utime+before.ru_stime)
                if a.mode=='score':assert elapsed<6,(i,name,elapsed)
                h=hashlib.sha256(sol.stdout).hexdigest()
                target=a.work/f'{row["file"]}.{name}.{rep}.out'
                target.write_bytes(sol.stdout)
                actual.append((name,rep,target,h,elapsed,cpu,sol.stderr.decode().strip()))
        if a.mode in ('fixed','replay'):
            assert len({obj[3] for obj in actual})==1,(row,[(t[0],t[3],t[6]) for t in actual])
        saved={}
        for name,rep,target,h,elapsed,cpu,diag in actual:
            if h not in saved:
                judge=subprocess.run([a.vis,f,target],cwd=td,text=True,check=True,capture_output=True,timeout=20)
                r=re.fullmatch(r'Score = (\d+)\s*',judge.stdout)
                assert r and int(r[1])>0,(f,name,judge)
                j=subprocess.run([a.independent,f,target],text=True,check=True,capture_output=True,timeout=25)
                score,bad=map(int,j.stdout.split())
                assert score==int(r[1]) and bad==0,(f,name,j.stdout,judge.stdout)
                saved[h]=(score,bad)
            q,b=saved[h]
            w.writerow(row|dict(arm=name,rep=rep,out_sha=h,wall=round(elapsed,8),cpu=round(cpu,8),score=q,disconnected=b,metrics=diag))
            out.flush()
        print(a.cohort,i+1,'/',len(rows),flush=True)
