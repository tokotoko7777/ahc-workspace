#!/usr/bin/env python3
import argparse,csv,hashlib,json,re,resource,subprocess,tempfile,time
from pathlib import Path
from replay import replay
p=argparse.ArgumentParser()
for q in ('vis','cohort','csv'):p.add_argument(q,type=lambda z:Path(z).resolve())
p.add_argument('arms',nargs='+')
p.add_argument('--cpu',type=int,default=2)
p.add_argument('--repeat',type=int,default=1)
p.add_argument('--scoring',choices=('timed','fixed'),default='timed')
p.add_argument('--save',type=Path)
p.add_argument('--resume',action='store_true',help='Append after the fully scored input prefix; discard only incomplete last input')
p.add_argument('--max-t',type=float,default=2.0)
a=p.parse_args()
arm=[(v.split('=')[0],Path(v.split('=',1)[1]).resolve()) for v in a.arms]
cohort=json.loads((a.cohort/'manifest.json').read_text())
if a.save:a.save.mkdir(parents=True,exist_ok=True)
columns=list(cohort[0])+['rep','arm','wall_s','cpu_s','turns','score','output_sha','metrics']
first=0
if a.resume and a.csv.is_file():
 expected={(str(j),name) for j in range(a.repeat) for name,_ in arm}
 with a.csv.open() as f:
  reader=csv.DictReader(f);assert reader.fieldnames==columns
  done=list(reader)
 step=len(expected)
 while first<len(cohort) and (first+1)*step<=len(done):
  records=done[first*step:(first+1)*step]
  valid={(r['rep'],r['arm']) for r in records}==expected
  valid=valid and all(r['file']==cohort[first]['file'] and r['input_sha']==cohort[first]['input_sha'] and r['output_sha'] and r['metrics'] is not None for r in records)
  if not valid:break
  first+=1
 assert len(done)-first*step<step,(first,len(done),'Not a complete matching prefix')
 if first*step!=len(done):
  with a.csv.open('w') as f:
   wr=csv.DictWriter(f,fieldnames=columns,lineterminator='\n')
   wr.writeheader();wr.writerows(done[:first*step])
with tempfile.TemporaryDirectory() as t,a.csv.open('a' if first else 'w') as h:
 output=Path(t)/'out.txt'
 w=csv.DictWriter(h,fieldnames=columns,lineterminator='\n')
 if not first:w.writeheader()
 for i,row in enumerate(cohort[first:],first):
  f=a.cohort/f'in/{row["file"]}.txt';raw=f.read_bytes()
  assert hashlib.sha256(raw).hexdigest()==row['input_sha']
  judge={}
  for rep in range(a.repeat):
   k=(i+rep)%len(arm);order=arm[k:]+arm[:k]
   if ((i+rep)//len(arm))%2:order=order[::-1]
   solutions=[]
   for name,path in order:
    t0=time.monotonic();b=resource.getrusage(resource.RUSAGE_CHILDREN)
    result=subprocess.run(['taskset','-c',str(a.cpu),path],capture_output=True,input=raw,timeout=max(2.1,a.max_t),check=True)
    end=time.monotonic()-t0;c=resource.getrusage(resource.RUSAGE_CHILDREN)
    cpu=c.ru_stime+c.ru_utime-b.ru_stime-b.ru_utime
    assert end<a.max_t or a.scoring=='fixed',(name,row['seed'],end)
    x=hashlib.sha256(result.stdout).hexdigest()
    inside=" ".join(result.stderr.decode().split())
    solutions.append((name,rep,x,end,cpu,result.stdout,inside))
   for name,rep,x,end,cpu,answer,info in solutions:
    if x not in judge:
     score,area,early,ncrop=replay(raw,answer)
     turns=ncrop
     output.write_bytes(answer)
     v=subprocess.check_output([a.vis,f,output],cwd=t,text=True,timeout=6).strip()
     assert v==f'Score = {score}',(name,row['seed'],v,score)
     judge[x]=turns,score
    turns,score=judge[x]
    assert not info or re.search(r'(?:^|\s)area='+str(score//25)+r'(?:\s|$)',info) or not info.startswith('area='),(info,score)
    if a.save:(a.save/(f'{row["file"]}.{name}.{rep}.out')).write_bytes(answer)
    w.writerow(row|dict(rep=rep,arm=name,wall_s=round(end,8),cpu_s=round(cpu,8),turns=turns,score=score,output_sha=x,metrics=info))
   h.flush()
  print(a.cohort.name,i+1,'/',len(cohort),flush=True)
