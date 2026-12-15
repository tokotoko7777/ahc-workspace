#!/usr/bin/env python3
import csv,os,re,sys,subprocess,tempfile,time
from pathlib import Path
from bench import csvrows,write,sha
from old_replay import replay,verify_vis
tool,work,bin,out=map(lambda x:Path(x).resolve(),sys.argv[1:])
os.sched_setaffinity(0,{int(os.environ.get("AHC059_CPU","6"))})
co=[r for r in csvrows(work/"cases.csv") if r["split"]=="fixed"]
ledger=[]
for i,r in enumerate(co):
 f=work/"in"/(r["case"]+".txt")
 data=f.read_bytes()
 assert r["input_sha256"]==sha(data)
 z={}
 with tempfile.TemporaryDirectory(dir=work) as d:
  for mode in ([0,1,2,4] if i%2==0 else [1,0,2,4]):
   start=time.perf_counter_ns()
   s=subprocess.run([bin,str(mode)],input=data,capture_output=True,timeout=25,check=True)
   proc_us=(time.perf_counter_ns()-start)//1000
   points=replay(data,s.stdout)[1];assert points==verify_vis(tool/"target/release/vis",f,s.stdout,Path(d))
   diag=dict(re.findall(r"(\w+)=(\d+)",s.stderr.decode()))
   if mode in (0,1):
    record=dict(r,variant=mode,points=points,proc_us=proc_us,output_sha256=sha(s.stdout),**diag)
    ledger.append(record);z[mode]=record
   else: print(r["case"],mode,s.stderr.decode().splitlines()[0],flush=True)
 assert z[0]["output_sha256"]==z[1]["output_sha256"] and z[0]["checked"]==z[1]["checked"]
 print(r["case"],"fixed_station",z[0]["checked"],z[0]["timed"],z[1]["timed"],z[0]["points"],flush=True)
write(out,ledger)
