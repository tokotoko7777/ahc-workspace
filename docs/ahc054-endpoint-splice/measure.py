#!/usr/bin/env python3
from pathlib import Path
from tempfile import TemporaryDirectory
import argparse,csv,hashlib,subprocess,os,re,time
p=argparse.ArgumentParser()
for z in ('tester','replay','case','meta','out'):p.add_argument(z,type=lambda s:Path(s).resolve())
p.add_argument('arms',nargs='+');p.add_argument('--start',type=int,default=0);p.add_argument('--stop',type=int,default=100000)
p.add_argument('--resume',action='store_true')
q=p.parse_args()
arms={a:Path(v).resolve()for a,v in (s.split('=',1)for s in q.arms)}
cols='cohort file seed N K input_sha layer arm turns path planted redraws actions wall_s output_sha goal_reveal spine_steps max_spine_edge unique_edges longest_run reversals tested valid novel residual entered chosen virt_mean early late stand'.split()
def sha(b):return hashlib.sha256(b).hexdigest()
def metrics(data):
 v=re.search(rb'^Z (.*)$',data,re.M)
 return dict(zip(cols[-10:],map(int,v[1].split()),strict=True)) if v else {}
redo=set()
if q.resume and q.out.exists():
 for r in csv.DictReader(q.out.open()):redo.add((r['file'],r['arm']))
with TemporaryDirectory() as u,q.out.open('a' if redo else 'w')as o:
 w=csv.DictWriter(o,fieldnames=cols,lineterminator='\n')
 if not redo:w.writeheader()
 for i,r in enumerate(csv.DictReader(q.meta.open())):
  if i<q.start:continue
  if i>=q.stop:break
  fi=(q.case/(r['file']+'.txt')).resolve();b=fi.read_bytes()
  assert r['input_sha']==sha(b)
  assert int(r['N'])==int(b.split()[0]) and int(r['K'])==sum(t.count(b'T')for t in b.splitlines()[1:1+int(r['N'])])
  arr=list(arms);j=i%len(arr);arr=arr[j:]+arr[:j]
  if i&1:arr.reverse()
  for k in arr:
   if (r['file'],k)in redo:continue
   tm=time.perf_counter()
   z=subprocess.run([q.tester,arms[k]],input=b,capture_output=True,check=True,timeout=5,cwd=u)
   dt=time.perf_counter()-tm;assert dt<2,(i,k,dt)
   f=Path(u)/'o';f.write_bytes(z.stdout)
   v=subprocess.run([q.replay,fi,f],env=os.environ|dict(AHC054_REPLAY_METRICS="1"),capture_output=True,check=True,timeout=8,cwd=u)
   score,planted,path,actions,redraws=map(int,v.stdout.split())
   s=re.search(rb'^Score = (\d+)$',z.stderr,re.M)
   assert s and int(s[1])==score and score>=path>0,(i,k,z.stderr)
   a=v.stderr.split();assert a[0]==b'D'
   w.writerow(r|dict(arm=k,turns=score,path=path,planted=planted,redraws=redraws,actions=actions,wall_s=round(dt,9),output_sha=sha(z.stdout))
       |dict(zip(cols[15:21],map(int,a[1:]),strict=True))|metrics(z.stderr));o.flush()
  if i%10==0:print(i,r['file'],flush=True)
