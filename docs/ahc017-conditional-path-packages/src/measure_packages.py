#!/usr/bin/env python3
import argparse,csv,hashlib,re,subprocess
from pathlib import Path
R=Path(__file__).resolve().parent.parent
p=argparse.ArgumentParser()
p.add_argument('inputs',type=Path);p.add_argument('capture',type=Path);p.add_argument('dest',type=Path)
a=p.parse_args();a.dest.mkdir(parents=True)
H=lambda b:hashlib.sha256(b).hexdigest()
rows=[];arm=[]
for r in csv.DictReader((a.capture/'captured.csv').open()):
    k=r['file'];f=(a.inputs/'in'/(k+'.txt')).resolve();g=(a.capture/(k+'.out')).resolve()
    assert H(f.read_bytes())==r['sha'] and H(g.read_bytes())==r['sol_sha']
    prefix=(a.dest/k).resolve()
    ans=subprocess.check_output([R/'build/route-package',f,g,prefix],timeout=35)
    ln=ans.splitlines()
    tag,*z=ln[0].split();assert tag==b'INFO'
    rows.append(r|dict(zip('pairs marginal divergent baseline_covered common_days'.split(),map(int,z),strict=True)))
    opts={}
    for x in ln[1:]:
       tag,*data=x.split();assert tag==b'ARM'
       s,*d=map(int,data);opts[s]=d
    for i,name in enumerate(('orig','conditional')):
        result=prefix.with_suffix('.'+name);h0=H(result.read_bytes())
        score=int(r['score'])
        if h0!=r['sol_sha']:
            rust=subprocess.check_output([R/'build/vis',f,result],cwd=a.dest)
            independent=subprocess.check_output([R/'build/score',f,result]).split()
            x=re.search(rb'^Score = (\d+)$',rust,re.M);assert x and int(x[1])==int(independent[0]) and int(independent[1])==0
            score=int(independent[0])
        o=opts.get(i,[0,0,0,1]+[-1]*12)
        stat=dict(zip('sample_gain hill_gain disconnect cycle day0 day1 day2 day3 edge0 edge1 edge2 edge3 edge4 edge5 edge6 edge7'.split(),o,strict=True))
        arm.append(r|dict(arm=name,new=score,gap=score-int(r['score']),out_sha=h0)|stat)
    print(k,rows[-1]['divergent'],[(x['arm'],x['new'],x['sample_gain'])for x in arm[-2:]],flush=True)
for name,rr in [('package-origin',rows),('package-results',arm)]:
    with (a.dest/(name+'.csv')).open('w')as f:
        w=csv.DictWriter(f,fieldnames=list(rr[0]),lineterminator='\n');w.writeheader();w.writerows(rr)
