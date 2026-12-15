#!/usr/bin/env python3
from pathlib import Path
import argparse,subprocess,time,sys,os
def main():
 p=argparse.ArgumentParser()
 for k in ("tools","work","build"):p.add_argument("--"+k,required=True,type=lambda x:Path(x).resolve())
 p.add_argument("--key",required=True);p.add_argument("--cohort",required=True)
 p.add_argument("--arms",nargs="+",required=True);p.add_argument("--cores",required=True)
 p.add_argument("--count",required=True,type=int)
 a=p.parse_args()
 cores=list(map(int,a.cores.split(",")))
 assert len(cores)==len(set(cores)) and set(cores)<=os.sched_getaffinity(0)
 code=Path(__file__).with_name("bench.py")
 cmd=[sys.executable,str(code),"run","--tools",str(a.tools),"--work",str(a.work),"--build",str(a.build),
      "--key",a.key,"--cohort",a.cohort,"--arms",*a.arms]
 children=[]
 try:
  for j,core in enumerate(cores):
   with (a.work/f"{a.key}-part-{j}.log").open("w") as o:
    c=subprocess.Popen(cmd+["--cpu",str(core),"--start",str(j*a.count//len(cores)),"--stop",str((j+1)*a.count//len(cores))],stdout=o,stderr=subprocess.STDOUT)
   children.append(c)
   if j==0:
    manifest=a.work/f"ledger-{a.key}"/"manifest.json"
    for _ in range(100):
     if manifest.exists() and manifest.stat().st_size:break
     time.sleep(.1)
  for c in children:assert c.wait()==0
 finally:
  for c in children:
   if c.poll() is None:c.terminate()
 subprocess.run(cmd+["--cpu",str(cores[0])],check=True)
if __name__=="__main__":main()
