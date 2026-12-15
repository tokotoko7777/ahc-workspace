#!/usr/bin/env python3
import argparse,csv,re,subprocess,hashlib
from pathlib import Path
from tempfile import TemporaryDirectory
from time import perf_counter
from independent import replay
p=argparse.ArgumentParser()
for key in ('vis','cases','manifest','csv'):p.add_argument(key,type=Path)
p.add_argument('arms',nargs='+');p.add_argument('--start',type=int,default=0);p.add_argument('--stop',type=int,default=10**8)
a=p.parse_args();vis=a.vis.resolve()
arms={k:Path(v).resolve() for k,v in (s.split('=',1) for s in a.arms)}
fields='file seed N M K arm input_sha output_sha cost reachable installed distinct_edges wall_s metrics'.split()
meta=list(csv.DictReader(a.manifest.open()))
with TemporaryDirectory() as td,a.csv.open('w') as f:
    out=Path(td)/'out.txt';w=csv.DictWriter(f,fieldnames=fields,extrasaction='ignore',lineterminator='\n');w.writeheader()
    for i in range(a.start,min(a.stop,len(meta))):
        row=meta[i];ipt=(a.cases/(row['file']+'.txt')).resolve();raw=ipt.read_bytes()
        assert raw.splitlines()[0].decode().split()==[row[k] for k in 'NMK']
        sha=hashlib.sha256(raw).hexdigest()
        if row.get('sha256'):assert sha==row['sha256']
        names=list(arms)
        for arm in names[i%len(names):]+names[:i%len(names)]:
            t=perf_counter();q=subprocess.run([arms[arm]],input=raw,capture_output=True,check=True,timeout=2.7);dt=perf_counter()-t
            assert dt<2,(i,arm,dt)
            cost,reach=replay(raw.splitlines(),q.stdout)
            out.write_bytes(q.stdout)
            x=subprocess.run([vis,ipt,out],cwd=td,capture_output=True,check=True,timeout=12)
            m=re.search(rb'Score = (\d+)',x.stdout+x.stderr)
            assert m and int(m[1])==cost,(i,arm,x.stdout,x.stderr)
            z=q.stderr.decode().strip()
            m=re.search(r'\bfinal=(\d+)',z)
            if m:assert int(m[1])==cost,(i,arm,z,cost)
            rows=[tuple(map(int,b.split())) for b in q.stdout.splitlines()[2:] if len(b.split())>1]
            w.writerow(dict(row,arm=arm,input_sha=sha,output_sha=hashlib.sha256(q.stdout).hexdigest(),cost=cost,
                reachable=reach,installed=len(rows),distinct_edges=1+sum(1+(x[1]!=x[2]) for x in rows),
                wall_s=f'{dt:.6f}',metrics=z.replace('\n',' | ')));f.flush()
        if i%8==0: print(i,row['file'],flush=True)
