import argparse,csv,hashlib,os,re,subprocess,sys,time
from pathlib import Path
ROOT=Path(__file__).resolve().parent.parent
sys.path.insert(0,str(ROOT/'local'))
from verify import read_board,transcript
p=argparse.ArgumentParser()
p.add_argument('cohort',type=Path);p.add_argument('dest',type=Path)
p.add_argument('--count',type=int,default=24);p.add_argument('--repeat',type=int,default=1)
p.add_argument('--start',type=int,default=0)
p.add_argument('--arms',default='old=incumbent,shadow=actual1,more=actual3,basis=actual2')
a=p.parse_args()
work=a.dest.resolve();work.mkdir(parents=True)
src=a.cohort.resolve();ar=dict(x.split('=')for x in a.arms.split(','))
REPLAY=ROOT/'build/replay';TESTER=ROOT/'official/target/release/tester'
sha=lambda b:hashlib.sha256(b).hexdigest()
with (work/'compare.csv').open('w') as f:
  out=None
  for i,row in enumerate(csv.DictReader((src/'meta.csv').open())):
    if i<a.start:continue
    if i>=a.start+a.count:break
    idx=row['idx'];inp=(src/'in'/(idx+'.txt'));b=inp.read_bytes()
    assert sha(b)==row['input_sha'];n,_,_,_=read_board(b)
    for r in range(a.repeat):
      schedule=list(ar)
      j=(i+r)%len(ar);schedule=schedule[j:]+schedule[:j]
      if (i+r)&1:schedule.reverse()
      for name in schedule:
        bin=ROOT/'build'/ar[name]
        t0=time.perf_counter()
        o=subprocess.run([TESTER,bin],input=b,check=True,timeout=4,capture_output=True)
        dt=time.perf_counter()-t0
        s=re.search(rb'^Score = (\d+)$',o.stderr,re.M)
        assert s and int(s[1])>0 and dt<2,(i,name,dt,o.stderr[-300:])
        file=work/f'{idx}.{name}.{r}.out';file.write_bytes(o.stdout)
        trace=subprocess.run([REPLAY,inp,file],check=True,timeout=8,capture_output=True,
                         env=os.environ|dict(AHC054_REPLAY_METRICS='1',AHC054_REPLAY_PROTOCOL='1'))
        val,placed,path,actions,draws=map(int,trace.stdout.split())
        assert val==int(s[1])==len(transcript(trace.stderr))
        last=next(t for t in trace.stderr.splitlines() if t.startswith(b'D '))
        bit=list(map(int,last.split()[1:]))
        diag=dict.fromkeys('mode planned changed add cut sim_diff sim_calls examined compute_ms'.split(),-1)
        k=re.search(rb'^BASIS (.*)$',o.stderr,re.M)
        if k:diag=dict(zip(diag.keys(),map(float,k[1].split()),strict=True))
        row2=row|dict(arm=name,rep=r,score=val,path=path,planted=placed,draws=draws,actions=actions,
                 wall_s=round(dt,9),output_sha=sha(o.stdout),replay_sha=sha(trace.stderr))|diag
        row2|=dict(zip('goal_reveal spine_steps max_spine_edge unique_edges longest_run reverses'.split(),bit,strict=True))
        if out is None:out=csv.DictWriter(f,fieldnames=list(row2),lineterminator='\n');out.writeheader()
        out.writerow(row2);f.flush()
        (work/f'{idx}.{name}.{r}.stderr').write_bytes(o.stderr)
        print(idx,name,r,val,round(dt,4),diag['sim_calls'],flush=True)
