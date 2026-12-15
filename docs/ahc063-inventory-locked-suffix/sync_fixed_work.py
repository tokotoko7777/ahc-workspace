#!/usr/bin/env python3
"""Compare the certificate implementation with full instrumented replay."""
import argparse,csv,re,tempfile,subprocess,statistics,time
from pathlib import Path
from benchmark import replay,sha
p=argparse.ArgumentParser()
for k in ('vis','cases','inc','slow','fast','stock','out'):p.add_argument(k,type=lambda x:Path(x).resolve())
a=p.parse_args()
with tempfile.TemporaryDirectory() as d,a.out.open('w') as f:
 d=Path(d);warm=d/'warm.txt';out=d/'out.txt'
 w=csv.writer(f,lineterminator='\n')
 w.writerow('case seed mode runs cost hashes median_ms min_ms max_ms sync_joins geo_sync sync_steps safely_skippable_steps'.split())
 for i,r in enumerate(csv.DictReader((a.cases/'meta.csv').open())):
  case=a.cases/(r['file']+'.txt');data=case.read_bytes()
  z=subprocess.run([a.inc],input=data,cwd=d,check=True,capture_output=True,timeout=2)
  warm.write_bytes(z.stdout)
  times={k:[] for k in ('stock','slow','fast')}
  checks={k:set() for k in times}
  observed={};val={}
  for n in range(4):
   keys=list(times);keys=keys[(i+n)%3:]+keys[:(i+n)%3]
   for k in keys:
    t=time.perf_counter_ns()
    y=subprocess.run([getattr(a,k),warm,'1','1200'],input=data,cwd=d,check=True,capture_output=True,timeout=2)
    times[k].append((time.perf_counter_ns()-t)/1e6)
    v=replay(data,y.stdout)['cost']
    assert v==int(re.search(rb'^Cost = (\d+)$',y.stderr,re.M)[1])
    ctr=re.search(rb'^sync (.+)$',y.stderr,re.M)
    observed[k]=list(map(int,ctr[1].split())) if ctr else ['']*5
    out.write_bytes(y.stdout)
    assert subprocess.run([a.vis,case,out],cwd=d,check=True,capture_output=True,timeout=5).stdout.strip()==f'Score = {v}'.encode()
    val[k]=v;checks[k].add(sha(out))
  assert len(checks['slow'])==len(checks['fast'])==1 and (checks['slow']==checks['fast'])
  assert observed['slow'][:3]==observed['fast'][:3] and observed['slow'][4]==observed['fast'][4]
  for k in ('stock','slow','fast'):
   q=observed[k];t=times[k]
   w.writerow([r['file'],r['seed'],k,len(t),val[k],';'.join(sorted(checks[k])),statistics.median(t),min(t),max(t),q[0],q[1],q[3],q[4]])
  f.flush()

