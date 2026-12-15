#!/usr/bin/env python3
import csv,pathlib,subprocess,sys
d=pathlib.Path(sys.argv[1]).resolve()
pin=[] if len(sys.argv)<3 or sys.argv[2]=='none' else ['taskset','-c',sys.argv[2]]
w=csv.writer(sys.stdout)
w.writerow(('file','mode','hash','trials','seconds'))
modes=['serial','batch','stack1','stack4']
for i,f in enumerate(sorted((d/'dev'/'in').glob('*.txt'))):
    seen=set()
    for mode in modes[i%4:]+modes[:i%4]:
        row=subprocess.check_output(pin+[str(d/'fixed_engines'),mode],input=f.read_bytes()).decode().strip().split(',')
        w.writerow((f.stem,mode,*row))
        seen.add(tuple(row[:2]))
    assert len(seen)==1
