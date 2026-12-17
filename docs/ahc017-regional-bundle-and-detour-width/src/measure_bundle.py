#!/usr/bin/env python3
import argparse,csv,hashlib,re,subprocess
from pathlib import Path
R=Path(__file__).resolve().parent.parent
p=argparse.ArgumentParser()
p.add_argument('cohort',type=Path);p.add_argument('capture',type=Path);p.add_argument('dest',type=Path)
a=p.parse_args();a.dest.mkdir(parents=True)
allr=[];allv=[]
H=lambda b:hashlib.sha256(b).hexdigest()
for r in csv.DictReader((a.capture/'captured.csv').open()):
    key=r['file']; f=a.cohort/'in'/(key+'.txt');k=(a.capture/(key+'.out')).resolve()
    assert H(f.read_bytes())==r['sha'] and H(k.read_bytes())==r['sol_sha']
    dest=(a.dest/key).resolve()
    raw=subprocess.check_output([R/'build/region-bundle',f.resolve(),k,dest],timeout=180)
    for row in raw.splitlines():
        tag,*a0=row.split()
        if tag==b'R':
            j=dict(zip('region inside cap_excluded disconnected matrix_rows dijkstra pair_raw hill_raw exact_raw sample_raw sample_on_true moved cycle day0 day1 day2 day3'.split(),map(int,a0),strict=True))
            allv.append(r|j)
        elif tag==b'FINAL':
            f0,g,h,x,s,rx,rs=map(int,a0);assert f0==int(r['score']) and x<=h<=g<=f0
            for name,score in [('pair',g),('hill',h),('cycle',x),('sample',s)]:
                v=dest.with_suffix('.'+name)
                official=subprocess.check_output([R/'build/vis',f.resolve(),v],cwd=a.dest)
                got=re.search(rb'^Score = (\d+)$',official,re.M)
                indep=subprocess.check_output([R/'build/score',f.resolve(),v]).split()
                assert got and int(got[1])==int(indep[0])==score and int(indep[1])==0,(official,indep)
                allr.append(r|dict(arm=name,result=score,delta=score-f0,exact_band=rx,sample_band=rs,out_sha=H(v.read_bytes())))
        else:raise RuntimeError(raw)
    print(key,f0,g,h,x,s,'region',rx,rs,flush=True)
for name,rr in [('regions',allv),('matrix-results',allr)]:
    with (a.dest/(name+'.csv')).open('w')as f:
      w=csv.DictWriter(f,fieldnames=list(rr[0]),lineterminator='\n');w.writeheader();w.writerows(rr)
