#!/usr/bin/env python3
"""A separate matched-initial-plan diagnostic on the development cohort."""
import csv, subprocess, time, re, tempfile,sys
from pathlib import Path
from benchmark import replay,sha
vis,cases,seed,inc,probe,out=[Path(x).resolve() for x in sys.argv[1:]]
with out.open("w") as f,tempfile.TemporaryDirectory() as dd:
 d=Path(dd);warm=d/'warm.txt';a=d/'a.txt'
 names='case seed N M C arm cost errors missing perfect bites moves length ms warm rollbacks crossed force_correct replay_probes replay_kept rollback_kept passes warm_sha256'.split()
 wr=csv.DictWriter(f,fieldnames=names,lineterminator='\n');wr.writeheader()
 for i,x in enumerate(csv.DictReader(seed.open())):
  q=(cases/(x['file']+'.txt')).resolve()
  b=q.read_bytes()
  sol=subprocess.run([inc],input=b,capture_output=True,check=True,timeout=2)
  warm.write_bytes(sol.stdout)
  w=replay(b,sol.stdout)
  assert w['cost']==int(re.search(rb'^Cost = (\d+)$',sol.stderr,re.M)[1])
  assert subprocess.run([vis,q,warm],capture_output=True,cwd=d,check=True).stdout.strip()==f"Score = {w['cost']}".encode()
  h=sha(warm)
  for j in range(4):
   m=(j+i)%4;k=['control','inventory_only','rollback_only','combined'][m]
   t=time.monotonic()
   z=subprocess.run([probe,warm,str(m),'350'],input=b,cwd=d,capture_output=True,check=True,timeout=1)
   ms=(time.monotonic()-t)*1000
   v=replay(b,z.stdout);v.pop('score')
   assert int(re.search(rb'^Cost = (\d+)$',z.stderr,re.M)[1])==v['cost']
   a.write_bytes(z.stdout)
   assert subprocess.run([vis,q,a],capture_output=True,cwd=d,check=True).stdout.strip()==f"Score = {v['cost']}".encode()
   zz=dict(zip(names[-9:-1],map(int,re.search(rb'^retro (.+)$',z.stderr,re.M)[1].split())))
   assert zz['warm']==w['cost'] and v['cost']<=w['cost']
   wr.writerow(dict(case=x['file'],seed=x['seed'],N=x['N'],M=x['M'],C=x['C'],arm=k,ms=round(ms,3),warm_sha256=h,**v,**zz))
   f.flush()

