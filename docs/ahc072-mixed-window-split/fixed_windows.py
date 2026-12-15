#!/usr/bin/env python3
"""Produce two complete same-color routes first, then attest the fixed windows."""
import argparse,csv,subprocess,tempfile,hashlib
from pathlib import Path
from verify import replay
p=argparse.ArgumentParser()
for k in ('vis','diag','cases','meta','out'):p.add_argument(k,type=lambda p:Path(p).resolve())
a=p.parse_args()
with a.out.open('w') as f,tempfile.TemporaryDirectory() as work:
 d=Path(work);first=d/'one.txt';second=d/'two.txt'
 w=csv.writer(f,lineterminator='\n')
 w.writerow('file seed plan l r shared full_size window_old window_pure window_pop window_split splits tested complete fast_ns slow_ns plan_sha'.split())
 for x in csv.DictReader(a.meta.open()):
  q=a.cases/(x['file']+'.txt');b=q.read_bytes()
  z=subprocess.run([a.diag,first,second],input=b,capture_output=True,check=True,timeout=4)
  h=[]
  for t in (first,second):
   v=t.read_bytes();j=subprocess.run([a.vis,q,t,'--no-vis'],cwd=d,capture_output=True,check=True)
   score=replay(b,v)[0]
   assert j.stdout.strip()==f'Score = {score}'.encode()
   h.append((score,hashlib.sha256(v).hexdigest()))
  for t in csv.reader(z.stdout.decode().splitlines()):
   assert int(t[4])==h[int(t[0])][0]
   w.writerow([x['file'],x['seed'],*t,h[int(t[0])][1]])
  f.flush()

