"""Fixed-work route/beam output differential; does not use held-out cases."""
import csv
import hashlib
from pathlib import Path
import subprocess
import sys
import time

old,fast,in_dir,dest=map(lambda x:Path(x).resolve(),sys.argv[1:])
with dest.open("w",newline="") as f:
    w=csv.writer(f,lineterminator="\n")
    w.writerow(("distributed_index","swaps","old_global_o3_seconds","fast_pragma_seconds","output_sha256"))
    for i in range(6):
        raw=(in_dir/f"{i:04}.txt").read_bytes()
        out={}
        for name,exe in ([("old",old),("fast",fast)] if i%2==0 else [("fast",fast),("old",old)]):
            t=time.perf_counter()
            output=subprocess.run([exe],input=raw,capture_output=True,check=True,timeout=4)
            out[name]=output.stdout,time.perf_counter()-t
            assert not output.stderr
        assert out["old"][0]==out["fast"][0],"changed beam/single-prune output"
        text=out["old"][0]
        w.writerow((i,int(text.split()[0]),f"{out['old'][1]:.6f}",f"{out['fast'][1]:.6f}",hashlib.sha256(text).hexdigest()))
print("PASS 6 distributed examples: original width-64 + old prune and fast pragma output identical")
