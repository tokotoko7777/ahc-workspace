#!/usr/bin/env python3
import csv,hashlib,json,os,queue,re,subprocess,tempfile,time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
base=Path(__file__).resolve().parent.parent
tag='rebuilddev';work=base/'run'/tag
ref={}; names=['hard','match','match-smallgroups','match-witness']
for row in csv.DictReader((base/'results'/f'{tag}.csv').open()):
    if row['arm'] in names:ref.setdefault(row['file'],{})[row['arm']]=row
now=(base/'results'/'calendar_cover');now.mkdir(exist_ok=True)
of=(base.parent/'ahc017_cut_holes_20261216'/'official'/'tools'/'target'/'release'/'vis')
vis=Path(os.getenv('AHC017_VIS',str(of))).resolve()
sha=lambda q:hashlib.sha256(q).hexdigest()
meta=[]
for case in json.loads((work/'manifest.json').read_text()):
    i=case['file'];inp=(work/'in'/f'{i}.txt')
    raw=inp.read_bytes();assert sha(raw)==case['input_sha']
    args=[work/f'{i}.{n}.{tag}.out' for n in names]
    for n,a in zip(names,args,strict=True):assert sha(a.read_bytes())==ref[i][n]['out_sha']
    target=now/f'{i}.out'; t=time.monotonic()
    z=subprocess.run(['taskset','-c',os.getenv('CORE','0'),base/'bin'/'cover-probe',*args],input=raw,capture_output=True,timeout=8,check=True)
    wall=time.monotonic()-t
    target.write_bytes(z.stdout)
    meta.append((case,inp,target,sha(z.stdout),wall,z.stderr.decode().strip()))
pool=queue.Queue()
workers=os.getenv('SCORES','1,2,3,4').split(',')
for core in workers:pool.put(core)
def read(item):
    case,inp,target,digest,wall,metrics=item
    i=case['file']; same=next((v for v in ref[i].values() if v['out_sha']==digest),None)
    best=min(int(v['score']) for v in ref[i].values())
    if same:score=int(same['score'])
    else:
        core=pool.get()
        try:
            with tempfile.TemporaryDirectory() as temp:
                a=subprocess.run(['taskset','-c',core,vis,inp,target],cwd=temp,text=True,check=True,capture_output=True,timeout=120)
                b=subprocess.run(['taskset','-c',core,base/'bin'/'independent',inp,target],text=True,check=True,capture_output=True,timeout=120)
                score,bad=map(int,b.stdout.split());m=re.fullmatch(r'Score = (\d+)\s*',a.stdout)
                assert m and int(m[1])==score and bad==0
        finally:pool.put(core)
    return dict(file=i,out_sha=digest,score=score,best_parent=best,old=int(ref[i]['hard']['score']),same_parent=same['arm'] if same else '',wall=wall,metrics=metrics)
with ThreadPoolExecutor(len(workers)) as t:rows=list(t.map(read,meta))
with (base/'results'/'calendar-cover.csv').open('w') as f:
    w=csv.DictWriter(f,fieldnames=list(rows[0]));w.writeheader();w.writerows(rows)
print('calendar cover rows',len(rows),'new',sum(not j['same_parent'] for j in rows),
      'best-parent',sum(j['best_parent'] for j in rows),'cover',sum(j['score'] for j in rows),
      'wallmax',max(j['wall'] for j in rows))
