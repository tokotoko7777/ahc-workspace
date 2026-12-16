#!/usr/bin/env python3
from pathlib import Path
import csv,hashlib,json,subprocess,tempfile
from replay import replay
p=Path(__file__).resolve().parent.parent
q=p/'dev'/'trace'
vis=p.parent/'ahc023_joint_temporal_routes_20261216'/'official'/'bin'/'release'/'vis'
old={(x['file'],x['arm']):x for x in csv.DictReader((p/'results'/'trace-parent.csv').open())}
rows=[]
for z in json.loads((q/'manifest.json').read_text()):
 f=q/'in'/(z['file']+'.txt');raw=f.read_bytes()
 assert hashlib.sha256(raw).hexdigest()==z['input_sha']
 for a in ('longtail','graph-lazy'):
  out=q/'parents'/(z['file']+'.'+a+'.0.out');assert hashlib.sha256(out.read_bytes()).hexdigest()==old[z['file'],a]['output_sha']
  r=subprocess.run(['taskset','-c','8',p/'bin'/'external-shift-probe2',out],input=raw,capture_output=True,check=True,timeout=8)
  score,_,_,_=replay(raw,r.stdout);sha=hashlib.sha256(r.stdout).hexdigest()
  if sha!=old[z['file'],a]['output_sha']:
   with tempfile.TemporaryDirectory() as d:
    f2=Path(d)/'out.txt';f2.write_bytes(r.stdout)
    actual=subprocess.check_output(['taskset','-c','8',vis,f,f2],cwd=d,text=True,timeout=20)
    assert actual.strip()==f'Score = {score}'
   dest=q/'shift-other'/f'{z["file"]}.{a}.out';dest.parent.mkdir(exist_ok=True);dest.write_bytes(r.stdout)
  rows.append(z|dict(arm=a,old=int(old[z['file'],a]['score']),score=score,output_sha=sha,metrics=r.stderr.decode().strip()))
with (p/'results'/'external-shift-other.csv').open('w') as f:
 w=csv.DictWriter(f,fieldnames=list(rows[0]),lineterminator='\n');w.writeheader();w.writerows(rows)
print('shift window probes',len(rows),'positive',sum(q['score']>q['old'] for q in rows),'gain',sum(q['score']-q['old'] for q in rows))
