#!/usr/bin/env python3
"""Rotate official judge comparisons; retain exact input hashes and the actual question tape."""
import argparse,csv,gzip,hashlib,json,os,re,subprocess,sys,time
from pathlib import Path
from anchor_deferred_audit import audit
p=argparse.ArgumentParser()
p.add_argument('study');p.add_argument('split');p.add_argument('arms',nargs='+')
p.add_argument('--low',type=int,default=None);p.add_argument('--upto',type=int)
p.add_argument('--shadow',action='store_true');p.add_argument('--scope-deferred',action='store_true')
a=p.parse_args()
r=Path(__file__).resolve().parent.parent
d=r/'dev'/a.split
def sha(z):return hashlib.sha256(z).hexdigest()
s=r/'results'/f'{a.study}-{a.split}.csv'
q=r/'raw'/f'{a.study}-{a.split}'
q.mkdir(exist_ok=True,parents=True)
seed_file=d/'manifest.json'
config=dict(seeds=sha(seed_file.read_bytes()),opts=vars(a),affinity=sorted(os.sched_getaffinity(0)),blobs={u:sha((r/u).read_bytes()) for u in [
  'tests/anchor_deferred_audit.py','tests/anchor_audit.py','tests/flow_audit_v3.py','tests/independent.py','tests/run_deferred.py','official/tester','bin/solver_time',*('bin/'+k for k in a.arms)]})
c=q/'config.json'
if c.is_file():assert json.loads(c.read_text())==config
else:c.write_text(json.dumps(config,indent=2,sort_keys=True)+'\n')
prev={(v['file'],v['arm']):v for v in csv.DictReader(s.open())} if s.is_file() else {}
tools=[r/'official/tester',r/'bin/solver_time']
rows=json.loads(seed_file.read_text())['rows']
if a.low is not None:rows=[v for v in rows if int(v['L'])<=a.low]
if a.scope_deferred:rows=[v for v in rows if int(v['M'])>=20 and 4<=int(v['L'])<=8]
with s.open('a') as fp:
 w=None
 for i,row in enumerate(rows[:a.upto]):
    f=row['file'];data=(d/'in'/(f+'.txt')).read_bytes();assert sha(data)==row['sha256']
    k=i//2%len(a.arms); arms=(a.arms[k:]+a.arms[:k])[::1 if i%2==0 else -1]
    for arm in arms:
      if (f,arm) in prev:continue
      tb=time.monotonic()
      z=subprocess.run(tools+[r/'bin'/arm],input=data,capture_output=True,timeout=2.35,check=True)
      wall=time.monotonic()-tb;assert wall<2.0,(f,arm,wall)
      for label,b in [('out',z.stdout),('log',z.stderr)]:
        (q/f'{f}-{arm}.{label}.gz').write_bytes(gzip.compress(b,3,mtime=0))
      try:res,shadow,full_shadow=audit(data,z.stdout,z.stderr)
      except Exception:
        print('AUDIT FAILURE',a.study,a.split,f,arm,flush=True);raise
      if a.shadow:
        plan=[]
        if res['anchor_passive']+res['anchor_paid_apply']>0:
          plan.append(('shadow',shadow,res['anchor_shadow']))
        if full_shadow!=shadow:
          plan.append(('full_shadow',full_shadow,res['deferred_full_shadow']))
        for label,tape,value in plan:
          file=q/f'{f}-{arm}.{label}'
          file.write_bytes(tape)
          o=subprocess.run([tools[0],sys.executable,r/'tests/replay_case.py',file],input=data,capture_output=True,
                           timeout=2.35,check=True)
          assert o.stdout==tape and re.findall(rb'^Score = (\d+)$',o.stderr,re.M)==[str(value).encode()]
          (q/f'{f}-{arm}.{label}.gz').write_bytes(gzip.compress(tape,3,mtime=0))
          file.unlink()
      result=dict(file=f,arm=arm,seed=row['seed'],m=row['M'],l=row['L'],w=row['W'],input_sha=row['sha256'],wall=f'{wall:.7f}',**res)
      if not w:
        w=csv.DictWriter(fp,fieldnames=list(result))
        assert not prev or set(result)==set(next(iter(prev.values())))
        if not prev:w.writeheader()
      w.writerow(result);fp.flush()
      print(f,arm,result['score'],result['queries'],result['likely'],result['hypothetical_positive'],
         result['anchor_paid'] if 'anchor_paid' in result else result['paid'],result['anchor_gain'],flush=True)
