#!/usr/bin/env python3
"""Formal measurement after the predeclared gate. Solver reads only via official tester."""
import argparse,csv,gzip,hashlib,json,os,subprocess,time
from pathlib import Path
from flow_audit_v3 import audit
p=argparse.ArgumentParser()
p.add_argument('shard',type=int);p.add_argument('workers',type=int)
a=p.parse_args()
assert 0<=a.shard<a.workers
archive=Path('authentic');here=Path.cwd();assert Path('checkpoints/PASSED').is_file()
binary=here/'bin/nominee';wrapper=here/'bin/solver_time';judge=here/'official/tester'
d=archive/'rows';d.mkdir(exist_ok=True)
cols=('file','seed','m','q','l','w','arm','wall','input_sha')
meta=list(csv.DictReader((archive/'meta.csv').open()))
assert len(meta)==3000
file=d/('formal-'+str(a.shard)+'.csv')
old={z['file']:z for z in csv.DictReader(file.open())} if file.is_file() else {}
sha=lambda b:hashlib.sha256(b).hexdigest()
raw=archive/'dialogue'/str(a.shard);raw.mkdir(parents=True,exist_ok=True)
freeze=dict(binaries={str(p.relative_to(here)):sha(p.read_bytes()) for p in (binary,wrapper,judge)},workers=a.workers,shard=a.shard,affinity=sorted(os.sched_getaffinity(0)),audit=sha((here/'tests/flow_audit_v3.py').read_bytes()))
stamp=raw/'run.json'
if stamp.is_file():assert json.loads(stamp.read_text())==freeze
else:stamp.write_text(json.dumps(freeze,indent=1)+'\n')
with file.open('a',newline='') as stream:
    writer=None
    for t,r in enumerate(meta):
        if t%a.workers!=a.shard:continue
        i=r['file'];data=(archive/'in'/(i+'.txt')).read_bytes();digest=sha(data)
        if i in old:
            verify=old[i]
            assert verify['input_sha']==digest and verify['seed']==r['seed']
            continue
        start=time.monotonic();ret=subprocess.run([judge,wrapper,binary],input=data,capture_output=True,timeout=2.5);elapsed=time.monotonic()-start
        if ret.returncode or elapsed>=2.0:
            raise RuntimeError((i,ret.returncode,elapsed,ret.stderr[-1024:]))
        out=ret.stdout;err=ret.stderr
        for label,bytes0 in [('out',out),('log',err)]:
            (raw/(i+'.'+label+'.gz')).write_bytes(gzip.compress(bytes0,compresslevel=2,mtime=0))
        sc,sh=audit(data,out,err)
        Q=tuple(int(r[s]) for s in ('N','M','Q','L','W'))
        assert Q==tuple(map(int,data.splitlines()[0].split())) and Q[0]==800
        w=dict(file=i,seed=r['seed'],m=r['M'],l=r['L'],w=r['W'],q=r['Q'],arm='candidate',
            wall=f'{elapsed:.7f}',input_sha=digest,**sc)
        if writer is None:
            writer=csv.DictWriter(stream,fieldnames=[*cols,*sc],lineterminator='\n')
            if not old:writer.writeheader()
            else:assert set(next(iter(old.values())))==set(writer.fieldnames)
        writer.writerow(w);stream.flush()
        if t//a.workers%10==0:print(i,sc['score'],sc['queries'],flush=True)
