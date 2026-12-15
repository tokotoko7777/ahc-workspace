#!/usr/bin/env python3
import os,re,csv,subprocess,sys,tempfile,time
from pathlib import Path
from bench import write,sha
from old_replay import replay,verify_vis
tools,work,binary,group,out,*base=sys.argv[1:]
tools,work,binary,out=map(lambda x:Path(x).resolve(),[tools,work,binary,out])
cpu=int(os.environ.get("AHC059_CPU","6"))
os.sched_setaffinity(0,{cpu})
path=work/("ledger-"+group)
mode=tuple(map(int,base[1:])) if len(base)>1 else (1,2,3,4,5,7,10,11)
ledger=[]
for i,f in enumerate(sorted(path.glob("*."+(base[0] if base else "old1720")+".out"))):
 case=f.name.split(".")[0]
 raw=work/"in"/(case+".txt")
 inp,old=raw.read_bytes(),f.read_bytes()
 score=16400-replay(inp,old)[0]
 with tempfile.TemporaryDirectory(dir=work) as d:
  for j in range(len(mode)):
   m=mode[(i+j)%len(mode)]
   command=[binary,str(m),"30"]
   t=time.perf_counter_ns()
   z=subprocess.run(command,input=inp+b"\n"+old,capture_output=True,check=True,timeout=2)
   dt=(time.perf_counter_ns()-t)//1000
   moves,now,_,_=replay(inp,z.stdout)
   assert now>=score and now==verify_vis(tools/"target/release/vis",raw,z.stdout,Path(d))
   diag=dict(re.findall(r"(\w+)=(\d+)",z.stderr.decode()))
   assert int(diag["before"])==16400-score
   assert int(diag["delta"])==now-score
   ledger.append(dict(case=case,after=moves,seed_old_sha=sha(old),new_sha=sha(z.stdout),process_us=dt,input_sha=sha(inp),**diag))
   print(case,m,score,now,dt,flush=True)
write(out,ledger)
