#!/usr/bin/env python3
"""Alternate arm order to benchmark a fixed stream of exact mixed layouts."""
import pathlib,subprocess,sys,time
exe=str(pathlib.Path(sys.argv[1]).resolve())
cpu=sys.argv[2] if len(sys.argv)>2 else "none"
pin=[] if cpu=="none" else ["taskset","-c",cpu]
digest=None
print("sequence,arm,layouts,wall_s,digest")
for i in range(4):
    for arm in (("old","fast") if i%2==0 else ("fast","old")):
        before=time.perf_counter()
        out=subprocess.check_output(pin+[exe,arm,"1400"],text=True).split()
        dt=time.perf_counter()-before
        assert out[:4]==["1400","layouts","91104","placements"]
        if digest is not None: assert out[-1]==digest
        digest=out[-1]
        print(f"{i},{arm},{out[0]},{dt:.6f},{digest}",flush=True)
