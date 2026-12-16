#!/usr/bin/env python3
"""Repeated CPU timing: only compare already official-audited, hash-identical outputs."""
import csv,hashlib,json,re,resource,statistics,subprocess,sys,time
from pathlib import Path
root=Path(sys.argv[1]).resolve();d=root/'run'/'scaffoldprefixinit'
arm=[('old',root/'run'/'zero-init0'),('fast',root/'run'/'zero-init1')]
audited={}
for x in csv.DictReader((root/'results'/'deep-zero-init.csv').open()):
    assert x['disconnected']=='0'
    audited.setdefault(x['file'],{})[x['arm']]=x['out_sha']
cases=json.loads((d/'manifest.json').read_text())
assert all(len(set(audited[x['file']].values()))==1 for x in cases)
r0=int(sys.argv[2]);core=sys.argv[3]
rows=[]
for rep in range(r0):
    for idx,t in enumerate(cases if rep%2==0 else cases[::-1]):
        fn=t['file'];raw=(d/'in'/(fn+'.txt')).read_bytes()
        assert hashlib.sha256(raw).hexdigest()==t['input_sha']
        for name,exe in (arm if (rep+idx)%2==0 else arm[::-1]):
            old=resource.getrusage(resource.RUSAGE_CHILDREN);beg=time.monotonic()
            q=subprocess.run(['taskset','-c',core,exe],input=raw,capture_output=True,check=True,timeout=7)
            after=resource.getrusage(resource.RUSAGE_CHILDREN);wall=time.monotonic()-beg
            cpu=after.ru_utime+after.ru_stime-old.ru_utime-old.ru_stime
            h=hashlib.sha256(q.stdout).hexdigest()
            assert h==audited[fn][name]
            report=q.stderr.decode();n=re.search(r'monotone_zero_roots=(\d+)',report)
            rows.append(dict(rep=rep,case=fn,arm=name,wall=wall,cpu=cpu,audited_hash=h,skipped=int(n[1]) if n else None))
with (root/'results'/'deep-zero-repeats.csv').open('w') as f:
    w=csv.DictWriter(f,fieldnames=list(rows[0]));w.writeheader();w.writerows(rows)
same={}
for i in range(r0):
    same[i]={a:sum(q['cpu'] for q in rows if q['arm']==a and q['rep']==i) for a,b in arm}
print(json.dumps(dict(per_round=same,ratio=statistics.median(v['fast']/v['old'] for v in same.values()),hashes=len(rows)),indent=2))
