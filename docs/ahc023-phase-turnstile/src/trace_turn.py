#!/usr/bin/env python3
import csv,sys,json,subprocess,hashlib,tempfile,time,resource
from pathlib import Path
from replay import replay
p=Path(__file__).resolve().parent.parent
o=p.parent/'ahc023_joint_temporal_routes_20261216'/'official'/'bin'/'release'/'vis'
a=p/'dev'/'trace'
manifest=json.loads((a/'manifest.json').read_text())
old={(x['file'],x['arm']):x for x in csv.DictReader((p/'results'/'trace-parent.csv').open())}
names=['adaptive','static-one','static-two','compute-only','all-same-tape','one-frees-unused']
rows=[]
for n,x in enumerate(manifest):
 i=x['file']; f=a/'in'/(i+'.txt')
 for arm in ['longtail','graph-lazy']:
  before=a/'parents'/(i+'.'+arm+'.0.out')
  orig=old[i,arm]
  raw=f.read_bytes(); assert hashlib.sha256(raw).hexdigest()==x['input_sha']
  assert hashlib.sha256(before.read_bytes()).hexdigest()==orig['output_sha']
  order=names[n%len(names):]+names[:n%len(names)]
  for name in order:
   j=names.index(name)+1; t=time.monotonic();b=resource.getrusage(resource.RUSAGE_CHILDREN)
   r=subprocess.run(['taskset','-c','0',p/'bin'/'tape-probe',before,str(j)],input=raw,capture_output=True,check=True,timeout=9)
   end=time.monotonic()-t;c=resource.getrusage(resource.RUSAGE_CHILDREN)
   sc,area,early,size=replay(raw,r.stdout);target=a/'probe'/(f'{i}.{arm}.{name}.out');target.parent.mkdir(exist_ok=True)
   target.write_bytes(r.stdout);h=hashlib.sha256(r.stdout).hexdigest()
   if h==orig['output_sha']:assert sc==int(orig['score'])
   else:
    with tempfile.TemporaryDirectory() as tmp:
     v=subprocess.check_output([o,f,target],cwd=tmp,timeout=6,text=True)
    assert v.strip()==f'Score = {sc}'
   rows.append(x|dict(parent=arm,arm=name,score=sc,old=int(orig['score']),delta=sc-int(orig['score']),output_sha=h,wall=round(end,6),cpu=round(c.ru_utime+c.ru_stime-b.ru_utime-b.ru_stime,6),metrics=r.stderr.decode().strip()))
 with (p/'results'/'trace-turn.csv').open('w') as out:
  w=csv.DictWriter(out,fieldnames=list(rows[0]),lineterminator='\n');w.writeheader();w.writerows(rows)
 print('trace',n+1,len(manifest),flush=True)
