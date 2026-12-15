#!/usr/bin/env python3
"""Compare every operation and fast pack turn count against the original code."""
from pathlib import Path
import subprocess as S,sys
files=sorted(Path(sys.argv[1]).glob('*.txt'))
total=0
for f in files:
    x=f.read_bytes()
    legacy=S.check_output(['./trace_baseline'],input=x)
    q=S.check_output(['./trace_check'],input=x+legacy)
    total+=int(q.split()[0])
print(f'{len(files)} inputs, {total} exact legacy trace and packing matches')
