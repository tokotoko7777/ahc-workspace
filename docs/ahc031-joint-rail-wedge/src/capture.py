#!/usr/bin/env python3
"""Use the unmodified 102nd-equivalent solver to obtain new legal input fixtures."""
import argparse,csv,hashlib,re,subprocess
from pathlib import Path
from benchmark import replay
R=Path(__file__).resolve().parent.parent
p=argparse.ArgumentParser();p.add_argument('inputs',type=Path);p.add_argument('dest',type=Path)
a=p.parse_args();a.dest.mkdir(parents=True)
H=lambda b:hashlib.sha256(b).hexdigest()
rows=[]
for z in csv.DictReader((a.inputs/'manifest.csv').open()):
    u=z['file']; f=(a.inputs/'in'/(u+'.txt')).resolve(); data=f.read_bytes();assert H(data)==z['sha']
    old=subprocess.check_output([R/'build/incumbent'],input=data,timeout=3.5)
    dest=(a.dest/(u+'.out')).resolve();dest.write_bytes(old)
    judge=subprocess.run([R/'build/vis',f,dest],cwd=a.dest,check=True,capture_output=True,timeout=5)
    report=re.search(rb'Score = (\d+)',judge.stdout+judge.stderr)
    book=replay(data,old);assert report and int(report[1])==book['score']
    rows.append(z|book|dict(raw_sha=H(old)))
    print(u,book['score'],book['h'],book['v'],book['area'],flush=True)
with (a.dest/'capture.csv').open('w')as f:
    w=csv.DictWriter(f,fieldnames=list(rows[0]),lineterminator='\n');w.writeheader();w.writerows(rows)
