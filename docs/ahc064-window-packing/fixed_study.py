#!/usr/bin/env python3
"""Fixed schedule study: each trace arm must reproduce its untouched pack count."""
import argparse, csv, statistics as S, subprocess as P
from pathlib import Path
a=argparse.ArgumentParser()
a.add_argument('inputs',type=Path);a.add_argument('case_ids',type=Path)
a.add_argument('destination',type=Path)
a=a.parse_args()
data=[]
for case_id,seed in enumerate(a.case_ids.read_text().split()):
    f=a.inputs/f'{case_id:04d}.txt'
    tr=P.check_output(['./trace_baseline'],input=f.read_bytes())
    logs=P.check_output(['./diag'],input=tr).decode().splitlines()
    assert len(logs)==33
    for line in logs:
        data.append([seed]+[int(x) for x in line.split(',')])
    print(seed, min(int(l.split(',')[2]) for l in logs),min(int(l.split(',')[5]) for l in logs),flush=True)
with a.destination.open('w',newline='') as f:
    w=csv.writer(f);w.writerow('seed,trial,ops,greedy,plain_lb,window_lb,repair,queries,passed,nodes,cutoffs,saves'.split(','));w.writerows(data)
