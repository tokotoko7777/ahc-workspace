#!/usr/bin/env python3
import argparse,csv,hashlib,json,re,resource,subprocess,time
from pathlib import Path
from replay import replay
p=argparse.ArgumentParser()
for k in ('cohort','answers','out'):p.add_argument(k,type=Path)
p.add_argument('arms',nargs='+')
p.add_argument('--cpu',type=int,default=3)
a=p.parse_args()
m=json.loads((a.cohort/'manifest.json').read_text())
arms=[(k,Path(v).resolve())for k,v in (x.split('=',1)for x in a.arms)]
keys='rev_n rev_sh rev_only rev_fixed_only rev_both rev_best rev_fixed_best rev_ranking rev_sweep rev_select_us rev_oracle_us rev_fixed_us rev_cut_single rev_cut_pair rev_cut_pass rev_total_us'.split()
with a.out.open('w') as out:
 w=csv.DictWriter(out,fieldnames=list(m[0])+['parent','arm','source_area','wall_s','cpu_s','out_sha']+keys,lineterminator='\n');w.writeheader()
 for i,r in enumerate(m):
  f=r['file'];raw=(a.cohort/'in'/f'{f}.txt').read_bytes()
  assert hashlib.sha256(raw).hexdigest()==r['input_sha']
  for parent in ('longtail','index'):
   result=(a.answers/f'{f}.{parent}.0.out').read_bytes()
   score,area,*_=replay(raw,result)
   for k,path in arms if i%2==0 else arms[::-1]:
    st=time.monotonic();cpu=resource.getrusage(resource.RUSAGE_CHILDREN)
    ans=subprocess.run(['taskset','-c',str(a.cpu),path],input=raw+b'\n'+result,capture_output=True,check=True,timeout=15)
    df=resource.getrusage(resource.RUSAGE_CHILDREN)
    metric={q:int(x) for q,x in re.findall(rb'(\w+)=(-?\d+)',ans.stderr)}
    metric={q.decode():x for q,x in metric.items()}
    assert metric['rev_fixed_only']==0
    w.writerow(r|dict(parent=parent,arm=k,source_area=area,wall_s=round(time.monotonic()-st,8),
                    cpu_s=round(df.ru_stime+df.ru_utime-cpu.ru_stime-cpu.ru_utime,8),
                    out_sha=hashlib.sha256(result).hexdigest(),**{q:metric.get(q,0) for q in keys}))
   out.flush()
  print(f,i+1,len(m),flush=True)
