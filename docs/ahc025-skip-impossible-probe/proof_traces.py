#!/usr/bin/env python3
"""Independent true-weight replay of all applied move certificates on development inputs."""
import argparse,csv,hashlib,json,re
from pathlib import Path
from bench import official,replay,STATS
p=argparse.ArgumentParser()
for k in ('tools','inputs','meta','solver'):p.add_argument(k,type=Path)
a=p.parse_args();counts=dict(cases=0,strict=0,neutral=0,non_monotone=0)
for x in csv.DictReader(a.meta.open()):
    data=(a.inputs/(x['file']+'.txt')).read_bytes()
    assert hashlib.sha256(data).hexdigest()==x['input_sha256']
    y,err,sec=official(a.tools.resolve(),a.solver.resolve(),data)
    st=re.search(rb'(?m)^CERT (.+)$',err)
    assert st,err
    st=dict(zip((*STATS,"pruned"),map(int,st[1].split()),strict=True))
    v=replay(data,y,st,False)
    assert v['absolute']==int(re.search(rb'(?m)^Score = (\d+)$',err)[1])
    counts['cases']+=1;counts['strict']+=v['strict_moves'];counts['neutral']+=v['moves']-v['strict_moves']
print(json.dumps(counts,indent=2))
