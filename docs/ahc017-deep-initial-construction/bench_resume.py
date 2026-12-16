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
p.add_argument('--score-timeout',type=int,default=35,help='official/independent scoring subprocess only, not solver')
a=p.parse_args()
assert a.core in os.sched_getaffinity(0)
rows=make(a.gen,a.original,a.excluded,a.work,a.cohort,a.count)
arms=[(k,Path(v).resolve()) for k,v in [e.split('=',1) for e in a.arms]]
data_path=a.work/(a.csv.stem+'.wall.json')
shards=a.work/(a.csv.stem+'.shards')
shards.mkdir(exist_ok=True)
def durable_json(path,obj):
    temp=path.with_suffix('.tmp')
    with temp.open('w') as out:
        json.dump(obj,out,sort_keys=True);out.write('\n');out.flush();os.fsync(out.fileno())
    os.replace(temp,path)
def hash(b):return hashlib.sha256(b).hexdigest()
binder={k:hash(p.read_bytes()) for k,p in arms}
plan=dict(binaries=binder,cases={r['file']:r['input_sha'] for r in rows},
          official=hash(a.vis.read_bytes()),independent=hash(a.independent.read_bytes()))
stamp=shards/'plan.json'
if stamp.exists():assert json.loads(stamp.read_text())==plan
else:durable_json(stamp,plan)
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
            chosen=shards/(row['file']+'.'+name+'.json')
            target=a.work/(f'{row["file"]}.{name}.{a.csv.stem}.out')
            if chosen.exists():
                saved=json.loads(chosen.read_text())
                assert saved['input_sha']==row['input_sha'] and saved['arm']==name
                assert saved['out_sha']==hash(target.read_bytes())
                results.append(saved);continue
            t=time.monotonic();b=resource.getrusage(resource.RUSAGE_CHILDREN)
            z=subprocess.run(['taskset','-c',str(a.core),prog],input=raw,capture_output=True,check=True,timeout=9)
            c=resource.getrusage(resource.RUSAGE_CHILDREN);delta=time.monotonic()-t
            assert 0<delta<6,(i,name,delta)
            h=hash(z.stdout); target=a.work/(f'{row["file"]}.{name}.{a.csv.stem}.out')
            target.write_bytes(z.stdout)
            saved=row|dict(arm=name,rep=0,out_sha=h,wall=round(delta,8),cpu=round(c.ru_stime+c.ru_utime-b.ru_stime-b.ru_utime,8),
                metrics=z.stderr.decode().strip())
            durable_json(chosen,saved)
            results.append(saved)
        print('solve',a.cohort,i+1,'/',len(rows),flush=True)
    durable_json(data_path,dict(binaries=binder,rows=results))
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
                done=shards/(f+'.'+h+'.score.json')
                if h not in cache and done.exists():
                    val=json.loads(done.read_text())
                    assert val['input_sha']==r['input_sha'] and val['out_sha']==h and not val['bad']
                    cache[h]=val['score'],val['bad']
                if h not in cache:
                    pre=['taskset','-c',str(core)]
                    judge=subprocess.run([*pre,a.vis,raw,target],cwd=temp,text=True,capture_output=True,check=True,timeout=a.score_timeout)
                    ma=re.fullmatch(r'Score = (\d+)\s*',judge.stdout)
                    assert ma and int(ma[1])>0,(f,judge.stdout)
                    independent=subprocess.run([*pre,a.independent,raw,target],text=True,capture_output=True,check=True,timeout=a.score_timeout)
                    score,bad=map(int,independent.stdout.split())
                    assert score==int(ma[1]) and bad==0,(f,r['arm'],score,bad,judge.stdout)
                    cache[h]=score,bad
                    durable_json(done,dict(input_sha=r['input_sha'],out_sha=h,score=score,bad=bad))
                r['score'],r['disconnected']=cache[h]
    finally:pool.put(core)
with ThreadPoolExecutor(max_workers=len(cpus)) as workers:
    for i,_ in enumerate(workers.map(score,groups.items()),1):
        print('score',a.cohort,i,'/',len(rows),flush=True)
with a.csv.open('w') as out:
    w=csv.DictWriter(out,fieldnames=list(results[0]),lineterminator='\n')
    w.writeheader();w.writerows(results)
