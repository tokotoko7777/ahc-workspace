#!/usr/bin/env python3
"""Only verify delivery entry point on already-used fresh solo probes (not scoring evidence)."""
import csv,json,hashlib,subprocess,re,sys
from pathlib import Path
from replay import replay
from replay_bits import replay_bits

def sha(x): return hashlib.sha256(x).hexdigest()
a=Path(sys.argv[1]).resolve()
r=list(csv.DictReader(Path('run/k4-dual-formal-prereg/solo9.csv').open()))
vis=Path('official/tools/target/release/vis').resolve()
result=[]
for i in (0,7):             # K4 T=12,004 and K4 T=12,003 on fresh generated solo probes
    case=r[i]
    inp=Path(case['input_path']).resolve()
    raw=inp.read_bytes();assert sha(raw)==case['input_sha']
    sol=subprocess.run([a/'solver'],input=raw,capture_output=True,check=True,timeout=6)
    out=a/(case['file']+'.out');out.write_bytes(sol.stdout)
    (a/(case['file']+'.err')).write_bytes(sol.stderr)
    j=subprocess.run([vis,inp,out],cwd=a,capture_output=True,check=True,timeout=15)
    (a/(case['file']+'.judge')).write_bytes(j.stdout)
    sc=int(re.fullmatch(rb'Score = (\d+)\s*',j.stdout)[1])
    assert replay(raw,sol.stdout)[:3]==replay_bits(raw,sol.stdout)[:3]
    assert sc==replay(raw,sol.stdout)[0]
    line,=[x.split()[1:] for x in sol.stderr.decode().splitlines() if x.startswith('K4DUAL ')]
    t=dict(zip(line[::2],line[1::2],strict=True));assert t['arm']=='3' and bool(int(t['applicable']))==(i==0)
    result.append(dict(file=case['file'],input_sha=sha(raw),T=int(case['T']),official=sc,independent=2,
                       arm=3,applicable=bool(int(t['applicable'])),output_sha=sha(sol.stdout)))
print(json.dumps(dict(no_args=True,result=result,formal_cases_opened=False,timing_claim=False),indent=2))
