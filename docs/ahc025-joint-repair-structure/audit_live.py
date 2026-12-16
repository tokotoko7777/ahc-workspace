#!/usr/bin/env python3
from pathlib import Path
import argparse,csv,subprocess,sys
from bench import independent_live,sha,replay
p=argparse.ArgumentParser()
p.add_argument('inputs',type=Path);p.add_argument('paired',type=Path)
p.add_argument('output',type=Path);p.add_argument('arms',nargs='+')
a=p.parse_args()
opts=dict((x.split('=',1)[0],Path(x.split('=',1)[1]).resolve())for x in a.arms)
caseids=sorted({r['file'] for r in csv.DictReader(a.paired.open())})[::5][:24]
with a.output.open('w') as f:
 w=csv.DictWriter(f,fieldnames=['file','arm','runtime','live_sha','rust_sha','same','score'],lineterminator='\n');w.writeheader()
 for r in csv.DictReader(a.paired.open()):
    if r['file'] not in caseids or r['arm'] not in opts:continue
    content=(a.inputs/'in'/(r['file']+'.txt')).read_bytes()
    assert sha(content)==r['input_sha256']
    output,dt=independent_live(opts[r['arm']],content)
    score=replay(content,output)['absolute']
    sh=sha(output)
    if sh==r['normal_sha']:assert int(r['absolute'])==score
    w.writerow(dict(file=r['file'],arm=r['arm'],runtime=f'{dt:.8f}',live_sha=sh,rust_sha=r['normal_sha'],same=int(sh==r['normal_sha']),score=score))
