#!/usr/bin/env python3
"""Aligned runs with two independent simulators; elapsed time is solver only."""
import argparse,csv,re,subprocess
from pathlib import Path
from tempfile import TemporaryDirectory
from time import perf_counter
from replay import replay,sha256
from replay_bits import replay_bits
p=argparse.ArgumentParser()
for name in ('vis','cases','manifest','csv'):p.add_argument(name,type=Path)
p.add_argument('--fractions',action='store_true')
p.add_argument('--fast-scorer',action='store_true')
p.add_argument('--compare-scorers',action='store_true')
p.add_argument('arms',nargs='+');p.add_argument('--start',type=int,default=0);p.add_argument('--stop',type=int,default=10**8)
a=p.parse_args();vis=a.vis.resolve()
arms={k:Path(v).resolve() for k,v in (s.split('=',1) for s in a.arms)}
fields='file seed K T D arm input_sha out_sha cost pours ops merges splits fractional_splits discard overflow end_mass error wall_s metrics'.split()
meta=list(csv.DictReader(a.manifest.open()))
with TemporaryDirectory() as tmp,a.csv.open('w') as f:
    out=Path(tmp)/'out.txt'
    wr=csv.DictWriter(f,fieldnames=fields,extrasaction='ignore',lineterminator='\n');wr.writeheader()
    for i in range(a.start,min(a.stop,len(meta))):
        row=meta[i];ip=(a.cases/(row['file']+'.txt')).resolve();raw=ip.read_bytes()
        assert [int(row[k]) for k in ('K','T','D')]==[int(raw.split()[j]) for j in (1,3,4)]
        if row.get('sha256'):assert row['sha256']==sha256(raw).hexdigest()
        names=list(arms);order=names[i%len(names):]+names[:i%len(names)]
        for k in order:
            t=perf_counter();z=subprocess.run([arms[k]],input=raw,capture_output=True,check=True,timeout=3.7);dt=perf_counter()-t
            assert dt<3,(row,k,dt)
            q=(replay_bits if a.fast_scorer else replay)(raw,z.stdout)
            if a.compare_scorers:
                q2=(replay if a.fast_scorer else replay_bits)(raw,z.stdout)
                assert q[:7]==q2[:7] and max(abs(a-b) for a,b in zip(q[7:],q2[7:]))<1e-7,(row,k,q,q2)
            assert (a.fractions or q[5]==0) and q[6]==0 and q[7]<1e-7
            out.write_bytes(z.stdout)
            o=subprocess.run([vis,ip,out],cwd=tmp,capture_output=True,check=True,timeout=10)
            m=re.search(rb'Score = (\d+)',o.stdout+o.stderr)
            assert m and q[0]==int(m[1]),(row,k,q,o.stdout,o.stderr)
            status=z.stderr.decode().strip()
            if any(line.startswith('PAINT ') for line in status.splitlines()):
                nums=list(map(int,next(line for line in status.splitlines() if line.startswith('PAINT ')).split()[1:]))
                assert nums[0]==q[0] and nums[9]==q[1] and nums[10]==q[3],(row,k,nums,q)
            if status.startswith('FRACTION '):assert int(status.split()[4])==q[0],(row,k,status,q)
            wr.writerow(dict(row,file=row['file'],arm=k,wall_s=f'{dt:.6f}',
                input_sha=sha256(raw).hexdigest(),out_sha=sha256(z.stdout).hexdigest(),metrics=status.replace('\n',' | '),
                **dict(zip(fields[8:18],q,strict=True))))
            f.flush()
        if i%8==0:print(i,row['file'],flush=True)
