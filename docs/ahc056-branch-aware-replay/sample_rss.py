import argparse,resource,subprocess,time,csv
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument('exe',type=Path);p.add_argument('cohort',type=Path)
p.add_argument('--cpu',type=int,default=4)
a=p.parse_args()
r=max(csv.DictReader((a.cohort/'manifest.csv').open()),key=lambda z:int(z['X']))
t=time.perf_counter()
d=subprocess.run(['taskset','-c',str(a.cpu),a.exe.resolve()],input=(a.cohort/'in'/f"{r['file']}.txt").read_bytes(),check=True,stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL,timeout=2)
print(a.cohort.name,r['file'],'X='+r['X'],f'{time.perf_counter()-t:.6f} wall seconds',resource.getrusage(resource.RUSAGE_CHILDREN).ru_maxrss,'KiB peak RSS')
