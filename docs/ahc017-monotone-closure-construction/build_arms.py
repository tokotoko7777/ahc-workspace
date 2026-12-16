#!/usr/bin/env python3
"""Compile fixed flag sets, no external optimisation or include dirs."""
import argparse,subprocess,os
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
p=argparse.ArgumentParser()
for k in ('source','flags','out'):p.add_argument(k,type=Path)
p.add_argument('--cores',nargs='+',type=int,default=[3,4,5,6,7,8])
a=p.parse_args();a.out.mkdir(parents=True,exist_ok=True)
lines=[s.split() for s in a.flags.read_text().splitlines() if s and not s.startswith('#')]
def compile_job(item):
 i,r=item
 d=a.out/r[0]
 dest=d.with_suffix('.tmp')
 subprocess.run(['taskset','-c',str(a.cores[i%len(a.cores)]),'g++','-std=gnu++23','-DAHC017_DIAG',*['-D'+x for x in r[1:]],a.source,'-o',dest],check=True)
 os.replace(dest,d)
 return r[0]
with ThreadPoolExecutor(max_workers=len(a.cores)) as ex:
 for key in ex.map(compile_job,enumerate(lines)):print(key,flush=True)
