#!/usr/bin/env python3
"""After formal only: no-argv delivery smoke on two already-generated solo probes."""
from pathlib import Path
import csv,hashlib,json,re,subprocess,sys
from replay import replay
from replay_bits import replay_bits
s=Path(sys.argv[1]).resolve();rows=list(csv.DictReader(Path(sys.argv[2]).open()))
d=Path(sys.argv[3]).resolve();d.mkdir(exist_ok=False)
vis=Path('official/tools/target/release/vis').resolve()
def sha(b):return hashlib.sha256(b).hexdigest()
rec=[]
for k in (0,6):
    row=rows[k];p=Path(row['input_path']).resolve();raw=p.read_bytes()
    assert sha(raw)==row['input_sha']
    b=subprocess.run([s],input=raw,capture_output=True,check=True,timeout=5)
    out=d/(row['file']+'.out');out.write_bytes(b.stdout);(d/(row['file']+'.err')).write_bytes(b.stderr)
    rr=subprocess.run([vis,p,out],cwd=d,capture_output=True,check=True,timeout=15)
    (d/(row['file']+'.judge')).write_bytes(rr.stdout)
    score=int(re.fullmatch(rb'Score = (\d+)\s*',rr.stdout)[1])
    assert replay(raw,b.stdout)[:3]==replay_bits(raw,b.stdout)[:3]
    assert replay_bits(raw,b.stdout)[0]==score
    assert sum(x.startswith(b'K5PILOT arm 3 ') for x in b.stderr.splitlines())==int(k==0)
    assert sum(x.startswith(b'K4DUAL arm 3 ') for x in b.stderr.splitlines())==1
    rec.append(dict(file=row['file'],K=int(row['K']),T=int(row['T']),input_sha=sha(raw),output_sha=sha(b.stdout),
                    score=score,official_and_independent=True,explicit_args_used=False))
print(json.dumps(rec,indent=2))
