#!/usr/bin/env python3
import argparse,csv,subprocess
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument('gen',type=Path);p.add_argument('out',type=Path);p.add_argument('start',type=int)
p.add_argument('n',type=int);a=p.parse_args()
out=a.out.resolve();out.mkdir(parents=True,exist_ok=True)
q=out/'seeds';seeds=[str(a.start+i) for i in range(a.n)];q.write_text('\n'.join(seeds)+'\n')
r=subprocess.run([a.gen.resolve(),q,'--dir',out/'in','--verbose'],capture_output=True,check=True)
(out/'meta.csv').write_bytes(r.stdout)
t=list(csv.DictReader(r.stdout.decode().splitlines()))
assert [x['seed'] for x in t]==seeds and len(t)==len(seeds)

