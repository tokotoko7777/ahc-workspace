#!/usr/bin/env python3
import argparse,csv,hashlib,os,re,subprocess,time
from pathlib import Path
from verify import audit,read_board,transcript,witness
here=Path(__file__).resolve().parent.parent
p=argparse.ArgumentParser()
p.add_argument('cohort',type=Path);p.add_argument('out',type=Path)
p.add_argument('--count',type=int);p.add_argument('--starts',type=int,default=0)
p.add_argument('--modes',default='0,1,2,3');p.add_argument('--actual',action='store_true');p.add_argument('--plan-dir',type=Path)
q=p.parse_args()
q.cohort=q.cohort.resolve();q.out=q.out.resolve();q.out.mkdir(parents=True)
modes=tuple(q.modes.split(',')); pos={}
h=lambda b:hashlib.sha256(b).hexdigest()
engine=here/'official/target/release/tester'
with (q.out/'values.csv').open('w') as of:
  writer=None
  for j,info in enumerate(csv.DictReader((q.cohort/'meta.csv').open())):
    if j<q.starts:continue
    if q.count is not None and j>=q.starts+q.count:break
    idx=info['idx']; f=q.cohort/'in'/(idx+'.txt')
    b=f.read_bytes();n,s,g,initial=read_board(b)
    assert info['input_sha']==h(b)
    if not q.actual:
      pp=q.out/(idx+'.plan')
      public=b'\n'.join(b.splitlines()[:n+1])+b'\n'
      if q.plan_dir:opt=(q.plan_dir/(idx+'.plan')).read_bytes().strip()
      else:opt=subprocess.run([here/'build/snapshot'],input=public,check=True,capture_output=True,timeout=4).stdout.strip()
      assert len(opt)==n*n and set(opt)<=set(b'01')
      pp.write_bytes(opt+b'\n')
      plan=[c==49 for c in opt]
      runtime_env=os.environ|dict(AHC054_CACHED_PLAN=str(pp))
    else:
      plan=None
      runtime_env=os.environ.copy()
    offsets=j%len(modes);order=modes[offsets:]+modes[:offsets]
    if j&1:order=order[::-1]
    arms={}
    for m in order:
      start=time.perf_counter()
      prog=here/'build'/(m if q.actual else 'm'+m)
      x=subprocess.run([engine,prog],input=b,check=True,capture_output=True,timeout=4,env=runtime_env)
      elapsed=time.perf_counter()-start
      score=re.search(rb'^Score = (\d+)$',x.stderr,re.M)
      assert score and int(score[1])>0,(idx,m,x.stderr[-1500:])
      o=q.out/f'{idx}.{m}.out';o.write_bytes(x.stdout)
      y=subprocess.run([here/'build/replay',f,o],check=True,capture_output=True,timeout=10,
                       env=os.environ|dict(AHC054_REPLAY_METRICS='1',AHC054_REPLAY_PROTOCOL='1'))
      moves,planted,Sg,live,draws=map(int,y.stdout.split())
      assert moves==int(score[1]),(m,idx,moves,score[1])
      certs,stat=witness(x.stderr)
      if plan is not None:
        history,guaranteed=audit(b,plan,x.stdout,y.stderr,certs,m)
        assert len(history)==moves
      else:
        history=transcript(y.stderr);guaranteed=0
      assert len(history)==moves
      (q.out/f'{idx}.{m}.stderr').write_bytes(x.stderr)
      (q.out/f'{idx}.{m}.trace').write_bytes(y.stderr)
      row=info|dict(arm=m,moves=moves,planted=planted,final_path=Sg,live=live,draws=draws,
                    exact_work=not q.actual,wall_s=round(elapsed,9),cert_lb=guaranteed,
                    trace_sha=h(repr(history).encode()),out_sha=h(x.stdout))|stat
      arms[m]=(moves,history,certs,row)
      if not writer:
        writer=csv.DictWriter(of,fieldnames=list(row),lineterminator='\n');writer.writeheader()
      writer.writerow(row);of.flush()
    if not q.actual and '0' in arms:
      assert '1' not in arms or arms['0'][:2]==arms['1'][:2],(idx,'lazy divergence')
      for m in set(arms)&{'2','3','4','5','6'}:
        moves,history,certs,row=arms[m]
        if certs:
          t=min(certs)
          assert history[:t]==arms['0'][1][:t] and history[t].pos==arms['0'][1][t].pos
          assert moves>arms['0'][0],(idx,m,'certified but not better')
        else:
          assert (moves,history)==arms['0'][:2],(idx,m,'uncertified divergence')
    print(idx,*(f"{k}:{v[0]}"+(f"({len(v[2])})" if v[2] else "") for k,v in arms.items()),flush=True)
