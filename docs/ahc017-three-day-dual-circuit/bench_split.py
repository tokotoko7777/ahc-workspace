#!/usr/bin/env python3
"""Keep the entire solution-time series on one idle core, audit separately afterward."""
import argparse,csv,hashlib,json,os,queue,re,resource,subprocess,tempfile,time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from cases import make
p=argparse.ArgumentParser()
for label in ('gen','vis','independent','original','excluded','work','csv'):
    p.add_argument(label,type=lambda s:Path(s).resolve())
p.add_argument('cohort');p.add_argument('count',type=int);p.add_argument('arms',nargs='+')
p.add_argument('--core',type=int,required=True);p.add_argument('--scorers',required=True)
a=p.parse_args()
assert a.core in os.sched_getaffinity(0)
rows=make(a.gen,a.original,a.excluded,a.work,a.cohort,a.count)
arms=[(k,Path(v).resolve()) for k,v in [e.split('=',1) for e in a.arms]]
data_path=a.work/(a.csv.stem+'.wall.json')
def hash(b):return hashlib.sha256(b).hexdigest()
binder={k:hash(p.read_bytes()) for k,p in arms}
if data_path.exists():
    q=json.loads(data_path.read_text())
    assert q['binaries']==binder
    results=q['rows']
    assert sorted((s['file'],s['arm']) for s in results)==sorted((r['file'],k) for r in rows for k,_ in arms)
else:
    results=[]
    for i,row in enumerate(rows):
        f=a.work/'in'/(row['file']+'.txt')
        raw=f.read_bytes(); assert hash(raw)==row['input_sha']
        period=len(arms);k=i%period
        order=arms[k:]+arms[:k]
        if (i//period)%2:order=order[::-1]
        for name,prog in order:
            t=time.monotonic();b=resource.getrusage(resource.RUSAGE_CHILDREN)
            z=subprocess.run(['taskset','-c',str(a.core),prog],input=raw,capture_output=True,check=True,timeout=9)
            c=resource.getrusage(resource.RUSAGE_CHILDREN);delta=time.monotonic()-t
            assert 0<delta<6,(i,name,delta)
            h=hash(z.stdout); target=a.work/(f'{row["file"]}.{name}.{a.csv.stem}.out')
            target.write_bytes(z.stdout)
            results.append(row|dict(arm=name,rep=0,out_sha=h,wall=round(delta,8),cpu=round(c.ru_stime+c.ru_utime-b.ru_stime-b.ru_utime,8),
                metrics=z.stderr.decode().strip()))
        print('solve',a.cohort,i+1,'/',len(rows),flush=True)
    data_path.write_text(json.dumps(dict(binaries=binder,rows=results),indent=2)+'\n')
groups={}
for r in results:groups.setdefault(r['file'],[]).append(r)
pool=queue.Queue()
cpus=[int(x) for x in a.scorers.split(',')]
for c in cpus:pool.put(c)
def score(item):
    f,entries=item
    cache={}; raw=a.work/'in'/(f+'.txt')
    assert all(hash(raw.read_bytes())==r['input_sha'] for r in entries)
    core=pool.get()
    try:
        with tempfile.TemporaryDirectory() as temp:
            for r in entries:
                target=a.work/(f'{r["file"]}.{r["arm"]}.{a.csv.stem}.out')
                h=hash(target.read_bytes());assert h==r['out_sha']
                if h not in cache:
                    pre=['taskset','-c',str(core)]
                    judge=subprocess.run([*pre,a.vis,raw,target],cwd=temp,text=True,capture_output=True,check=True,timeout=35)
                    ma=re.fullmatch(r'Score = (\d+)\s*',judge.stdout)
                    assert ma and int(ma[1])>0,(f,judge.stdout)
                    independent=subprocess.run([*pre,a.independent,raw,target],text=True,capture_output=True,check=True,timeout=35)
                    score,bad=map(int,independent.stdout.split())
                    assert score==int(ma[1]) and bad==0,(f,r['arm'],score,bad,judge.stdout)
                    cache[h]=score,bad
                r['score'],r['disconnected']=cache[h]
    finally:pool.put(core)
with ThreadPoolExecutor(max_workers=len(cpus)) as workers:
    for i,_ in enumerate(workers.map(score,groups.items()),1):
        print('score',a.cohort,i,'/',len(rows),flush=True)
with a.csv.open('w') as out:
    w=csv.DictWriter(out,fieldnames=list(results[0]),lineterminator='\n')
    w.writeheader();w.writerows(results)
