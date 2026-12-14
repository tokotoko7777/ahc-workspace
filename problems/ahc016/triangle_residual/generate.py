#!/usr/bin/env python3
"""Generate the documented AHC016 paired cases with the public Rust generator."""
import argparse
import csv
from pathlib import Path
import subprocess
import tempfile

p=argparse.ArgumentParser(description=__doc__)
for name in ['gen','cases','out']:
    p.add_argument(name,type=Path)
a=p.parse_args()
gen=a.gen.resolve()
a.out.mkdir(parents=True,exist_ok=True)
with tempfile.TemporaryDirectory(prefix='graphorean-generate-') as temp:
    w=Path(temp);f=w/'seed.txt'
    for i,row in enumerate(csv.DictReader(a.cases.open())):
        f.write_text(row['seed']+'\n')
        m,e=map(int,(row['m'],row['eps100']))
        subprocess.run([gen,f,'--M',str(m),'--eps',f'{e/100:.2f}'],cwd=w,check=True)
        inp=(w/'in'/'0000.txt').read_bytes()
        assert inp.split()[:2]==[str(m).encode(),f'{e/100:.2f}'.encode()]
        (a.out/f'{i:04}.txt').write_bytes(inp)

