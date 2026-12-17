#!/usr/bin/env python3
"""Read-only check of exactly the five retained static17 tapes, fixed q19 pool B=20."""
import argparse
import csv
import hashlib
import importlib
import json
import math
from pathlib import Path
import re
import subprocess
import sys

CASES=('20-1','20-2','21-0','21-1','21-2')
RENDER={
 'study_pool_q19.py':'54c1752c6553017e224b62034eb28731c127adcd00b3c592e46f73b471f0bcde',
 'matched_pool48.py':'f2c4f0f8a393d7b0d9ad0a63bd7eed2e3585ced2235cd759f0c43231d19295dc',
 'reusable_wells48.py':'050c5a4214b2890f0f106818b894d8addaff5e18f19bc7e970253bc1e5ce15a9',
 'replay_q19_exact':'1becea312a690becbb4e993483b61ff1c1f270c8886da5cbf60034691001e982',
}
VIS='8be0b5885eb0a13bf7114f5d2e0b0f84e62632b312a7fe16a06b2a5c5b02a102'
CSV='5beca18098ab90fc20436bd3719e5d32f03f0447167163f651f297f3b274c09b'

def sha(x):return hashlib.sha256(x.read_bytes()).hexdigest()
def req(ok,label):
    if not ok:raise ValueError(label)

def call(exe,args,loc,label):
    with (loc/(label+'.stdout')).open('wb')as o,(loc/(label+'.stderr')).open('wb')as e:
        r=subprocess.run([exe,*args],capture_output=False,stdout=o,stderr=e,cwd=loc,check=False,timeout=7)
    req(r.returncode==0,label+' returned nonzero')
    return (loc/(label+'.stdout')).read_bytes()

def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--enable-static17-replay',action='store_true')
    for f in ('frozen-render','measured','input-shas','vis','out'):ap.add_argument('--'+f,type=Path,required=True)
    a=ap.parse_args()
    if not a.enable_static17_replay:ap.error('explicit static17 permission required')
    root=a.frozen_render.resolve(strict=True)
    data=a.measured.resolve(strict=True);out=a.out.resolve();vis=a.vis.resolve(strict=True)
    req(not any(q==out or q in out.parents or out in q.parents for q in (root,data)),
        'output directory must be new and outside existing input/measurements')
    req(sha(data/'summary.csv')==CSV,'previous experiment CSV hash differs')
    req(all(sha(root/f)==d for f,d in RENDER.items()) and sha(vis)==VIS,'frozen tools hash differs')
    known=dict((name,d)for d,name in (z.split(maxsplit=1) for z in a.input_shas.read_text().splitlines()))
    with (data/'summary.csv').open() as f:
        scores={x['case']:x for x in csv.DictReader(f) if x['arm']=='static17'}
    req(tuple(scores)==CASES,'wrong table membership')
    pins={}
    for c in CASES:
        name=f'measured/{c}/input.txt';i=root/'run-q19'/name
        t=data/c/'static17'/'tape.txt';j=t.parent/'report.json'
        req(sha(i)==known[name] and sha(t)==scores[c]['tape_sha256'] and sha(j)==scores[c]['json_sha256'],
            'prior files corrupted for '+c)
        pins[c]={'input':sha(i),'tape':sha(t),'report':sha(j)}
    out.mkdir(exist_ok=False)
    (out/'metadata.json').write_text(json.dumps(dict(scope='existing A tapes only, absolute official replay not standings',
                                          cases=CASES,pinned_tapes=pins,render=RENDER,vis=VIS,prior_summary_sha256=CSV),indent=2)+'\n')
    sys.path.insert(0,str(root))
    pool=importlib.import_module('study_pool_q19')
    ans=[]
    for c in CASES:
        d=out/c;d.mkdir();row=dict(case=c)
        ip=root/'run-q19'/'measured'/c/'input.txt'
        tp=data/c/'static17'/'tape.txt';old=tp.parent/'report.json'
        try:
            lab=json.loads(old.read_text())
            req(lab['arm']=='static17' and lab['tape_model_feasible'],'unexpected candidates')
            n,k,h,T,D,q,seq,_,_=pool.read_case(ip.read_bytes(),tp.read_bytes())
            p=pool.plan(q,k,seq)
            fixed=[None]*20; g,paths=pool.geometry_one(n,q)
            req(n==20 and q==19 and h==1000 and len(paths)==20 and p['peak']==20,'not q19/B20')
            pred=pool.predicted(q,h,p,fixed)
            txt,ops,_=pool.render(n,q,seq,p,fixed,g,paths)
            req(len(ops)==pred['O']==lab['result']['O_at_cap']<=T and p['V']==lab['result']['V'],'changed pool plan')
            route=d/'pool20.out';route.write_text(txt)
            r=json.loads(call(root/'replay_q19_exact',[ip,tp,route],d,'integer'))
            s=call(vis,[ip,route],d,'official')
            m=re.fullmatch(rb'Score = ([0-9]+)\s*',s);req(m is not None,'no official score')
            official=int(m[1]);material=D*(r['V']-h);err=r['error_sum']*10000
            req(0<official==r['score_math_estimate']==lab['result']['math_cost_not_official'],'absolute score disagreement')
            req((r['H'],r['O'],r['V'],r['ending_q_units'])==(h,len(ops),p['V'],p['rem_units']),
                'independent integer trajectory mismatch')
            req(math.isclose(err,lab['result']['error_points'],abs_tol=5e-10,rel_tol=5e-12),'mix error disagreement')
            req(sha(ip)==pins[c]['input'] and sha(tp)==pins[c]['tape'],'source changed during check')
            row.update(status='official+independent',q=q,peak=p['peak'],K=k,D=D,T=T,V=r['V'],H=h,
                       end_q_units=r['ending_q_units'],O=len(ops),turn_margin=T-len(ops),material=material,
                       colour_error_points=err,colour_error_rounded=official-1-material,
                       absolute_official_score=official,output_sha256=sha(route))
            if (d/'vis.html').is_file():
                row['vis_html_sha256']=sha(d/'vis.html')
        except (OSError,ValueError,KeyError,AssertionError,subprocess.TimeoutExpired) as exc:
            row.update(status='unconfirmed',reason=repr(exc))
        (d/'verification.json').write_text(json.dumps(row,indent=2)+'\n');ans.append(row)
    with (out/'static17-replay.csv').open('w',newline='')as f:
        w=csv.DictWriter(f,list(dict.fromkeys(k for a in ans for k in a)));w.writeheader();w.writerows(ans)
    return 0 if all(x['status']=='official+independent' for x in ans) else 2

if __name__=='__main__':sys.exit(main())
