#!/usr/bin/env python3
"""Case-locked, serial matching. Official and independent all-pairs verification."""
import argparse,csv,hashlib,json,os,resource,re,subprocess,time,fcntl,tempfile
from pathlib import Path
p=argparse.ArgumentParser()
for z in ['vis','independent','inputs','out']:p.add_argument(z,type=Path)
p.add_argument('--start',type=int,required=True);p.add_argument('--end',type=int,required=True)
p.add_argument('--score-only',action='store_true')
p.add_argument('arms',nargs='+')
a=p.parse_args()
assert len(os.sched_getaffinity(0))==1
sha=lambda b:hashlib.sha256(b).hexdigest()
def put_json(path,d):
    tmp=path.with_suffix('.tmp')
    with tmp.open('w') as f:
        json.dump(d,f,ensure_ascii=False);f.write('\n');f.flush();os.fsync(f.fileno())
    tmp.replace(path)
def cpu():
    r=resource.getrusage(resource.RUSAGE_CHILDREN)
    return r.ru_utime+r.ru_stime
arms={}
for z in a.arms:
    k,s=z.split('=',1);f,*args=s.split(',')
    arms[k]=[str(Path(f).resolve()),*args]
ref=(a.inputs/'manifest.json').read_bytes()
data=json.loads(ref)[a.start:a.end]
out=a.out.resolve();out.mkdir(parents=True,exist_ok=True)
plan=dict(arms={k:[sha(Path(f).read_bytes()),*args] for k,(f,*args) in arms.items()},manifest=sha(ref),
          vis=sha(a.vis.read_bytes()),independent=sha(a.independent.read_bytes()),runner=sha(Path(__file__).read_bytes()),
          cpu=sorted(os.sched_getaffinity(0)),start=a.start,end=a.end,locked=True)
m=out/'plan.json'
if m.exists():assert json.loads(m.read_text())==plan
else:put_json(m,plan)
with open(os.environ.get('AHC017_LOCK','/tmp/ahc-matched-benchmark.lock'),'a+') as lock:
    fcntl.flock(lock,fcntl.LOCK_EX)
    if (out.parent/'.pause_at').exists() and time.time()>=float((out.parent/'.pause_at').read_text()):
        raise SystemExit(44)
    with tempfile.TemporaryDirectory() as temp:
        results=[]
        for index,row in enumerate(data,a.start):
            keys=list(arms);shift=index%len(keys);order=keys[shift:]+keys[:shift]
            if (index//len(keys))%2:order.reverse()
            f=(a.inputs/'in'/(row['file']+'.txt')).resolve()
            raw=f.read_bytes();assert sha(raw)==row['sha256']
            scored={}
            for k in order:
                ans=out/(row['file']+'-'+k+'.out')
                timing=ans.with_suffix('.json')
                if timing.exists():
                    v=json.loads(timing.read_text())
                    assert v['out_sha']==sha(ans.read_bytes()) and v['file']==row['file']
                else:
                    assert not a.score_only
                    t=time.perf_counter();c=cpu()
                    z=subprocess.run(arms[k],input=raw,capture_output=True,timeout=6,check=True)
                    delay=time.perf_counter()-t;spent=cpu()-c
                    assert delay<6
                    ans.write_bytes(z.stdout)
                    v=row|dict(arm=k,out_sha=sha(z.stdout),wall=round(delay,8),cpu=round(spent,8),order=order.index(k),
                        metrics=z.stderr.decode().strip())
                    put_json(timing,v)
                assert v['arm']==k and v['order']==order.index(k)
                results.append(v)
            # Judge after the entire matched case. A shared wall time belongs
            # only to the contestant process, not these two judges.
            for v in results[-len(order):]:
                k=v['arm'];ans=out/(row['file']+'-'+k+'.out')
                h=v['out_sha'];log=out/(row['file']+'-'+h+'.score.json')
                if log.exists():sv=json.loads(log.read_text());assert sv['out_sha']==h and sv['input_sha']==row['sha256']
                else:
                    vis=str(a.vis.resolve());ind=str(a.independent.resolve())
                    s=subprocess.run([vis,f,ans],cwd=temp,text=True,capture_output=True,check=True,timeout=30)
                    q=re.fullmatch(r'Score = (\d+)\s*',s.stdout)
                    assert q,(f,k,s.stdout,s.stderr)
                    b=subprocess.run([ind,f,ans],cwd=temp,text=True,capture_output=True,check=True,timeout=30)
                    val,bad=map(int,b.stdout.split())
                    assert val==int(q[1]) and bad==0 and val>0,(f,k,val,bad,s.stdout)
                    sv=dict(out_sha=h,input_sha=row['sha256'],score=val,disconnected=bad)
                    put_json(log,sv)
                assert sv['disconnected']==0
                v['score']=sv['score'];v['disconnected']=sv['disconnected']
            print('matched',row['file'],{r['arm']:r['score'] for r in results[-len(order):]},flush=True)
        if results:
            with (out/'cases.csv').open('w') as f:
                w=csv.DictWriter(f,fieldnames=list(results[0]),lineterminator='\n')
                w.writeheader();w.writerows(results)
