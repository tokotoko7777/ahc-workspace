#!/usr/bin/env python3
"""Run two independent implementations on the exact same prepared output."""
import subprocess,sys
from pathlib import Path
from time import perf_counter
from replay import replay
from replay_bits import replay_bits
a=Path(sys.argv[1]).resolve()
dt=[0,0]; count=0;splits=0
for i,f in enumerate(sys.argv[2:]):
    raw=Path(f).read_bytes()
    out=subprocess.run([a],input=raw,capture_output=True,check=True,timeout=3.5).stdout
    q=[None,None]
    for k in [i%2,1-i%2]:
        t=perf_counter();q[k]=(replay,replay_bits)[k](raw,out);dt[k]+=perf_counter()-t
    assert q[0][:7]==q[1][:7] and max(abs(x-y) for x,y in zip(q[0][7:],q[1][7:]))<1e-7
    count+=1;splits+=q[0][5]
print(f'{count} identical outputs, {splits} fractional splits; original independent {dt[0]:.6f}s, bitset independent {dt[1]:.6f}s')
