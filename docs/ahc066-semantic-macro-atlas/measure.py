#!/usr/bin/env python3
import argparse,csv,tempfile,subprocess,time,hashlib,re
from pathlib import Path
from verify import independent,judge
x=argparse.ArgumentParser()
for k in ['vis','cases','meta','out']:x.add_argument(k,type=Path)
x.add_argument('arms',nargs='+');x.add_argument('--start',type=int,default=0);x.add_argument('--stop',type=int,default=50000)
x.add_argument('--shards',type=int,default=1);x.add_argument('--shard',type=int,default=0)
x.add_argument('--resume',action='store_true')
a=x.parse_args()
finished=set()
if a.resume and a.out.exists():
 for r in csv.DictReader(a.out.open()):
  z=(r['case'],r['arm']);assert z not in finished;finished.add(z)
arms={k:Path(v).resolve() for k,v in (t.split('=',1) for t in a.arms)}
vis=a.vis.resolve()
fields='case seed N M T arm cost expanded completed registered n_p first_reg_key start_site pickup_before_reg elapsed_ms before graphs beams mutants input_sha output_sha word tape_checks tape_win tape_improve reordered transform_maps semantic_eq semantic_dups semantic_shorter two_evals synth_queries synth_found synth_nodes windows window_wins transfer_tries transfer_wins service_evals service_wins'.split()
with tempfile.TemporaryDirectory() as d,a.out.open('a' if finished else 'w') as f:
 w=csv.DictWriter(f,fieldnames=fields,lineterminator='\n')
 if not finished:w.writeheader()
 ans=Path(d)/'answer.txt'
 meta=list(csv.DictReader(a.meta.open()))
 for i in range(a.start,min(a.stop,len(meta))):
  if i%a.shards!=a.shard:continue
  row=meta[i]
  case=(a.cases/(row['file']+'.txt')).resolve();data=case.read_bytes()
  n,m,t=map(int,data.splitlines()[0].split())
  assert (n,m,t)==tuple(int(row[k]) for k in ['N','M','T'])
  order=list(arms);v=i%len(order);qs={}
  for k in order[v:]+order[:v]:
   if (row['file'],k) in finished:continue
   start=time.perf_counter();p=subprocess.run([arms[k]],input=data,capture_output=True,cwd=d,check=True,timeout=1.99)
   elapsed=(time.perf_counter()-start)*1000;assert elapsed<1930
   score,e,yes,no,nested,reg=independent(data,p.stdout)
   assert m==yes==no and score<=t and e<=t
   info=dict(re.findall(r'(\w+)=([\w-]+)',p.stderr.decode()))
   assert int(info['case_score'])==score and int(info['exp'])==e
   assert int(info.get('switched','0'))==max(0,reg-1)
   ans.write_bytes(p.stdout)
   assert judge(vis,case,ans,d)==score
   ops=p.stdout.decode().split();t0=ops.index('M') if 'M' in ops else -1
   pp=ops[:t0].count('S') if t0>=0 else -1
   if 'pre_swaps'in info and int(info.get('reg_site','-1'))>=0:assert pp==int(info['pre_swaps'])
   w.writerow(dict(case=row['file'],seed=row['seed'],N=n,M=m,T=t,arm=k,cost=score,expanded=e,completed=yes,
     registered=reg,n_p=ops.count('P'),first_reg_key=t0,start_site=int(info.get('reg_site','-1')),pickup_before_reg=pp,
     elapsed_ms=round(elapsed,3),before=info.get('before'),graphs=info.get('graphs'),beams=info.get('beams'),
     mutants=info.get('mutants'),input_sha=hashlib.sha256(data).hexdigest(),output_sha=hashlib.sha256(p.stdout).hexdigest(),
     word=info.get('wordA',''),**{x:info.get(x,'0') for x in fields[-18:]}))
   f.flush();qs[k]=score
  if i%5==0:print(i,qs,flush=True)

