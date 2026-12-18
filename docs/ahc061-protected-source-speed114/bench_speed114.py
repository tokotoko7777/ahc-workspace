#!/usr/bin/env python3
"""One serial lane with matched case order, arm order alternation and full replays."""
from pathlib import Path
import argparse,hashlib,os,sys,gzip,json,csv,subprocess,re,time
from replay import replay,sha
from statistics import mean
import resource
a=argparse.ArgumentParser()
a.add_argument('tester',type=Path)
a.add_argument('inputs',type=Path)
a.add_argument('out',type=Path)
a.add_argument('arms',nargs='+')
a.add_argument('--mp',action='store_true')
a.add_argument('--start',type=int,default=0)
a.add_argument('--end',type=int)
a.add_argument('--reps',type=int,default=1)
a.add_argument('--reverse',action='store_true')
a.add_argument('--locked',action='store_true')
r=a.parse_args()
assert len(os.sched_getaffinity(0))==1
def check_pause():
    until=r.out.parent/'.pause_at'
    if until.exists() and time.time()>=float(until.read_text().strip()):
        print("pause requested before next batch",r.out,flush=True)
        sys.exit(44)
if r.locked:
    check_pause()
    import fcntl
    locked=open(os.environ.get("AHC061_LOCK","/tmp/ahc-matched-benchmark.lock"),'a+')
    fcntl.flock(locked,fcntl.LOCK_EX)
    check_pause()
arms={}
for part in r.arms:
    label,cmd=part.split('=',1)
    argv=cmd.split(',')
    arms[label]=[str(Path(argv[0]).resolve()),*argv[1:]]
assert len(arms)==len(r.arms)
out=r.out;out.mkdir(parents=True,exist_ok=True)
smeta={'tester':sha(r.tester),'inputs':sha(r.inputs/'meta.csv'),'arms':{k:[sha(Path(v[0])),*v[1:]] for k,v in arms.items()},'mp':r.mp,'reverse':r.reverse,'locked':r.locked,'cpu':list(os.sched_getaffinity(0)),'runner':sha(Path(__file__)),'replay':sha(Path(__file__).with_name('replay.py'))}
meta=out/'meta.json'
if meta.exists():assert json.loads(meta.read_text())==smeta
else:meta.write_text(json.dumps(smeta,indent=2)+'\n')
rows=list(csv.DictReader((r.inputs/'meta.csv').open()))[r.start:r.end]
rows=[x for x in rows if not r.mp or int(x['M'])>2]
acc={k:[] for k in arms}
cols='file seed M U arm rep order score wall cpu_user cpu_system cpu moves telemetry diag self mix gate consensus'.split()
with (out/'cases.csv').open('w') as fp:
    w=csv.DictWriter(fp,fieldnames=cols,lineterminator='\n');w.writeheader()
    for rep in range(r.reps):
        for i,row in enumerate(rows):
            order=list(arms)
            shift=(((i+(r.start if r.inputs.name in ("natural","stress") else 0))//2)+rep)%len(order)
            order=order[shift:]+order[:shift]
            if (i%2==1)^r.reverse^bool(rep%2):order.reverse()
            src=r.inputs/'in'/(row['file']+'.txt')
            data=src.read_bytes()
            assert hashlib.sha256(data).hexdigest()==row['sha256']
            for pos,k in enumerate(order):
                fn=out/(row['file']+'-'+k+'-'+str(rep))
                jr=fn.with_suffix('.json')
                if jr.exists():
                    obj=json.loads(jr.read_text());assert obj['order']==pos
                else:
                    rup=resource.getrusage(resource.RUSAGE_CHILDREN)
                    t=time.perf_counter()
                    res=subprocess.run([r.tester.resolve(),*arms[k]],input=data,env={**os.environ,'AHC061_TRACE':'1'},capture_output=True,timeout=2.0,check=True)
                    wall=time.perf_counter()-t
                    rim=resource.getrusage(resource.RUSAGE_CHILDREN)
                    cpu_user=rim.ru_utime-rup.ru_utime
                    cpu_system=rim.ru_stime-rup.ru_stime
                    fn.with_suffix('.log.gz').write_bytes(gzip.compress(res.stderr,mtime=0))
                    turns=[list(map(int,x.split())) for x in re.findall(rb'^Turn (.+)$',res.stderr,re.M)]
                    ind=replay(data,turns)
                    assert res.returncode==0 and wall<2.0
                    assert re.findall(rb'^Score = (\d+)$',res.stderr,re.M)==[str(ind).encode()]
                    assert re.findall(rb'^Raw score = (\d+)$',res.stderr,re.M)==[str(ind).encode()]
                    config=re.findall(rb'^Config88 (.+)$',res.stderr,re.M)
                    assert len(config)==1 and list(map(int,config[0].split()))==list(map(int,arms[k][1:7]))+[45],(k,config,arms[k])
                    expect={'old':0,'cache':1,'select':2,'both':3}[k]
                    mode=re.findall(rb'^Mode114 (.+)$',res.stderr,re.M)
                    assert mode==[str(expect).encode()],(k,mode)
                    solver_cpu=re.findall(rb'^Self114 (.+)$',res.stderr,re.M)
                    assert len(solver_cpu)==1 and 0<float(solver_cpu[0])<2,(k,solver_cpu)
                    def note(key):return ' '.join(x.decode() for x in re.findall(b'^'+key+b' (.+)$',res.stderr,re.M))
                    obj=dict(file=row['file'],seed=row['seed'],M=row['M'],U=row['U'],arm=k,rep=rep,order=pos,score=ind,wall=round(wall,7),cpu_user=round(cpu_user,7),cpu_system=round(cpu_system,7),cpu=round(cpu_user+cpu_system,7),moves=hashlib.sha256(repr(turns).encode()).hexdigest(),telemetry=note(b'Telemetry'),diag=note(b'Reselect')+';'+note(b'Bridge'),self=note(b'Self114'),mix=note(b'Mix66'),gate=note(b'Gate69'),consensus='0')
                    jr.write_text(json.dumps(obj)+'\n')
                w.writerow(obj);fp.flush()
                acc[k].append(obj)
            if (i+1)%6==0:print('case',i+1,{k:sum(t['score'] for t in x) for k,x in acc.items()},flush=True)
for k,items in acc.items():
    print(k,len(items),sum(t['score'] for t in items),round(max(t['wall'] for t in items),4),round(mean(t['wall'] for t in items),4))
