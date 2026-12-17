#!/usr/bin/env python3
"""Exact same recipe -> exact same output bytes and independent score."""
import json,csv,hashlib,subprocess,re,sys
from pathlib import Path
from replay import replay
from replay_bits import replay_bits

def sha(b):return hashlib.sha256(b).hexdigest()
solver=Path(sys.argv[1]).resolve()
d=Path(sys.argv[2]).resolve()
ref=Path(sys.argv[3]).resolve()
out=Path(sys.argv[4]).resolve()
out.mkdir(exist_ok=False)
vis=Path('official/tools/target/release/vis').resolve()
rows=list(csv.DictReader((ref/'scores.csv').open()))
result=[]
for r in rows:
    if int(r['mode'])!=1:continue
    f=d/'in'/(r['case']+'.txt');b=f.read_bytes();assert sha(b)==r['input_sha']
    q=r['q'];key=f"{r['case']}-q{q}-m1"
    p=subprocess.run([solver,q,'1','0'],input=b,capture_output=True,check=True)
    assert (ref/(key+'.out')).read_bytes()==p.stdout and sha(p.stdout)==r['out_sha']
    o=out/(key+'.out');o.write_bytes(p.stdout)
    (out/(key+'.err')).write_bytes(p.stderr)
    v=subprocess.run([vis,f,o],cwd=out,capture_output=True,check=True)
    sc=int(re.fullmatch(rb'Score = (\d+)\s*',v.stdout)[1]);(out/(key+'.judge')).write_bytes(v.stdout)
    assert sc==replay(b,p.stdout)[0]==replay_bits(b,p.stdout)[0]==int(r['official'])
    result.append(dict(file=key,score=sc,sha=sha(p.stdout),same=True))
assert len(result)==6
print(json.dumps(result,indent=2))
