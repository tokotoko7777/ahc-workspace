#!/usr/bin/env python3
import csv,pathlib,subprocess,sys
d=pathlib.Path(sys.argv[1]).resolve()
pin=[] if len(sys.argv)<3 or sys.argv[2]=='none' else ['taskset','-c',sys.argv[2]]
w=csv.writer(sys.stdout)
w.writerow(('file','mode','hash','trials','seconds'))
for j,f in enumerate(sorted((d/'dev'/'in').glob('*.txt'))):
    order=('serial','batch') if j%2==0 else ('batch','serial')
    seen=set()
    for m in order:
        row=subprocess.check_output(pin+[str(d/'fixed_work'),m],input=f.read_bytes()).decode().strip().split(',')
        w.writerow((f.stem,m,*row))
        seen.add(tuple(row[:2]))
    assert len(seen)==1
