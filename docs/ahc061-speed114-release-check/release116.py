from pathlib import Path
import argparse,csv,fcntl,json,os,re,resource,subprocess,sys,time,gzip,hashlib
P=Path('.').resolve();sys.path.insert(0,str(P/'tools'))
from replay import replay,sha
E=sys.argv[1:];assert not E
assert os.sched_getaffinity(0)=={6}
D=P/'release116-results';D.mkdir(exist_ok=True)
L=P.parent/'ahc-research-recovery-20261217/benchmark.lock'
T=P/'official/target/release/tester'
binaries={'old':P/'build/release116-protected','fast':P/'build/speed114-submit'}
from datetime import datetime as dt
cutoff=int(dt.fromisoformat('2026-12-18T17:55:00+09:00').timestamp())
spec={'tester':sha(T),'bins':{k:sha(f)for k,f in binaries.items()},'inputs':{}}
cases={}
for g in ('natural','forced'):
 d=P/'historical'/f'opening100-{g}'
 meta=list(csv.DictReader((d/'meta.csv').open()))
 cases[g]=[]
 for m in sorted({int(r['M'])for r in meta}):
  row=min((r for r in meta if int(r['M'])==m),key=lambda x:x['sha256'])
  f=d/'in'/(row['file']+'.txt')
  assert sha(f)==row['sha256']
  cases[g].append((row,f));spec['inputs'][g+'/'+row['file']]=row
(D/'manifest.json').write_text(json.dumps(spec,indent=2)+'\n')
out=[]
for g,items in cases.items():
 for i,(row,f) in enumerate(items):
  assert time.time()<cutoff-10
  with L.open() as lock:
   fcntl.flock(lock,fcntl.LOCK_EX)
   assert time.time()<cutoff-10
   for trace in ([True,False] if i==0 else [True]):
    order=(('old','fast') if (i+(g=='forced')+(not trace))%2==0 else ('fast','old'))
    for k in order:
     env=dict(os.environ)
     env.pop('AHC061_TRACE',None)
     if trace:env['AHC061_TRACE']='1'
     t=time.perf_counter()
     pre=resource.getrusage(resource.RUSAGE_CHILDREN)
     z=subprocess.run([T,binaries[k]],input=f.read_bytes(),env=env,capture_output=True,check=True,timeout=2)
     post=resource.getrusage(resource.RUSAGE_CHILDREN)
     cpu=post.ru_utime-pre.ru_utime+post.ru_stime-pre.ru_stime
     wall=time.perf_counter()-t
     score=re.findall(rb'^Score = (\d+)$',z.stderr,re.M)
     assert len(score)==1 and score==re.findall(rb'^Raw score = (\d+)$',z.stderr,re.M)
     moves=[list(map(int,x.split()))for x in re.findall(rb'^Turn (.+)$',z.stderr,re.M)]
     assert not trace or replay(f.read_bytes(),moves)==int(score[0])
     assert trace or not moves
     assert b'Config88'not in z.stderr and b'Telemetry'not in z.stderr
     rec=dict(panel=g,file=row['file'],M=int(row['M']),U=int(row['U']),trace=trace,arm=k,raw=int(score[0]),wall=wall,all_cpu=cpu,
          moves=hashlib.sha256(repr(moves).encode()).hexdigest()if trace else None)
     out.append(rec)
     stem=f"{g}-{row['file']}-{k}-{int(trace)}"
     (D/(stem+'.log.gz')).write_bytes(gzip.compress(z.stderr,mtime=0))
     (D/(stem+'.json')).write_text(json.dumps(rec)+'\n')
     print(g,row['file'],k,trace,rec['raw'],round(wall,5),flush=True)
with (D/'cases.csv').open('w')as fp:
 w=csv.DictWriter(fp,fieldnames=list(out[0]),lineterminator='\n');w.writeheader();w.writerows(out)
