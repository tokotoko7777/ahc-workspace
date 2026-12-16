#!/usr/bin/env python3
"""Independent peak-RSS sample per fresh process pair (does not change solver)."""
import argparse,csv,json,re,subprocess,sys
from pathlib import Path
from bench import replay
p=argparse.ArgumentParser()
for k in ('tools','inputs','meta','candidate'):p.add_argument(k,type=Path)
p.add_argument('--n',type=int,default=8)
a=p.parse_args()
rows=list(csv.DictReader(a.meta.open()))
tester=a.tools.resolve()/'target/release/tester'
sample=sorted(rows,key=lambda r:-int(r['N'])*int(r['D'])*max(int(r['Q']),int(r['N'])))[:a.n//2]
sample+=sorted([r for r in rows if int(r['D'])==2],key=lambda r:-int(r['N'])*int(r['Q']))[:a.n-len(sample)]
out={}
for x in sample:
    data=(a.inputs/(x['file']+'.txt')).read_bytes()
    # Fresh Python helper resets RUSAGE_CHILDREN for every tested pair.
    helper="""import resource,subprocess,sys
s=subprocess.run(sys.argv[1:],input=sys.stdin.buffer.read(),capture_output=True)
sys.stdout.buffer.write(s.stdout);sys.stderr.buffer.write(s.stderr);sys.stderr.flush()
print('RSS',resource.getrusage(resource.RUSAGE_CHILDREN).ru_maxrss,file=sys.stderr)
raise SystemExit(s.returncode)
"""
    z=subprocess.run([sys.executable,'-c',helper,tester,a.candidate.resolve()],input=data,capture_output=True,check=True)
    score=int(re.search(rb'(?m)^Score = (\d+)$',z.stderr)[1]);rss=int(re.search(rb'(?m)^RSS (\d+)$',z.stderr)[1])
    assert replay(data,z.stdout)['absolute']==score
    out[x['file']]=dict(score=score,peak_kib=rss)
print(json.dumps(dict(max_peak_kib=max(v['peak_kib'] for v in out.values()),cases=out),indent=2))
