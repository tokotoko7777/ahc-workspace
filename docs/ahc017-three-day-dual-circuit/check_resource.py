import json,os,subprocess,sys,time
from pathlib import Path
solver=Path(sys.argv[1]).resolve()
input=Path(sys.argv[2]).resolve()
output=Path(sys.argv[3]).resolve()
core=sys.argv[4]
with input.open('rb') as inp,output.open('wb') as out:
    start=time.monotonic()
    p=subprocess.Popen(['taskset','-c',core,solver],stdin=inp,stdout=out,stderr=subprocess.DEVNULL)
    pid,status,usage=os.wait4(p.pid,0)
    p.returncode=os.waitstatus_to_exitcode(status)
    assert p.returncode==0 and pid==p.pid
    dt=time.monotonic()-start
print(json.dumps(dict(input=input.name,solver=solver.name,wall_s=round(dt,8),peak_RSS_KiB=usage.ru_maxrss,CPU_s=usage.ru_utime+usage.ru_stime)))
assert dt<6 and usage.ru_maxrss<1024*1024
