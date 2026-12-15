#!/usr/bin/env python3
import csv,pathlib,subprocess,sys
root=pathlib.Path(sys.argv[1]).resolve();cpu=sys.argv[2] if len(sys.argv)>2 else "none"
pin=[] if cpu=="none" else ["taskset","-c",cpu]
w=csv.writer(sys.stdout)
w.writerow(("file","experiment","hash","rounds","pair_evals","wall"))
dev=root/"dev_slow"/"in"
if not dev.exists():dev=root/"dev"/"in"
for ix,p in enumerate(sorted(dev.glob("*.txt"))):
    arms=("fixed_slow","fixed_fast") if ix%2==0 else ("fixed_fast","fixed_slow")
    record=[]
    for a in arms:
        r=subprocess.check_output(pin+[str(root/a)],input=p.read_bytes()).decode().strip().split(',')
        record.append(r)
        w.writerow((p.stem,a,*r))
    assert record[0][:3]==record[1][:3]
