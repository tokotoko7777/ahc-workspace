#!/usr/bin/env python3
"""Official scorer and separate connectivity verifier; multi-source independent audit on a preregistered subset."""
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
import csv,re,argparse,hashlib,json,os,queue,time,tempfile,subprocess
p=argparse.ArgumentParser()
for k in ('vis','independent','cases','solved','scores'):p.add_argument(k,type=lambda s:Path(s).resolve())
p.add_argument('--cpu',default='')
p.add_argument('--independent-step',type=int,default=41)
p.add_argument('--wait',action='store_true')
p.add_argument('--stop',type=int,default=2000)
p.add_argument('--start',type=int,default=0)
a=p.parse_args()
wo=a.scores;wo.mkdir(parents=True,exist_ok=True)
cpus=[int(x) for x in a.cpu.split(',') if x] or [min(os.sched_getaffinity(0))]
slot=queue.Queue()
for c in cpus:slot.put(c)
def valid(raw,out):
    b=raw.splitlines();n,m,d,k=map(int,b[0].split())
    e=[tuple(int(x) for x in line.split()[:2]) for line in b[1:m+1]]
    x=list(map(int,out.split()))
    assert len(x)==m and all(1<=a<=d for a in x)
    assert max(x.count(j) for j in range(1,d+1))<=k
    invalid=0
    for j in range(1,d+1):
        par=list(range(n+1));comps=n
        def root(i):
            while par[i]!=i:par[i]=par[par[i]];i=par[i]
            return i
        for (u,v),a in zip(e,x,strict=True):
            if a!=j:
                u,v=root(u),root(v)
                if u!=v:par[u]=v;comps-=1
        invalid+=comps!=1
    return invalid
def run(i):
    name=f'{i:04d}'
    result=wo/(name+'.json')
    if result.exists():return
    src=a.cases/(name+'.txt')
    out=a.solved/(name+'.out')
    meta=a.solved/(name+'.json')
    if a.wait:
        while not meta.exists():time.sleep(.4)
    assert meta.exists() and out.exists()
    c=slot.get()
    try:
        full=json.loads(meta.read_text())
        inp=src.read_bytes();answer=out.read_bytes()
        assert full['input_sha']==hashlib.sha256(inp).hexdigest() and full['output_sha']==hashlib.sha256(answer).hexdigest()
        assert 0<full['wall_s']<6
        fail=valid(inp,answer)
        prefix=['taskset','-c',str(c)]
        with tempfile.TemporaryDirectory() as work:
            t=time.monotonic()
            req=subprocess.run([*prefix,a.vis,src,out],cwd=work,text=True,capture_output=True,check=True,timeout=25)
            elapsed=time.monotonic()-t
        m=re.fullmatch(r'Score = (\d+)\s*',req.stdout)
        assert m and int(m[1])>0,(name,req)
        score=int(m[1])
        independently=(i%a.independent_step==0)
        if independently:
            z=subprocess.run([*prefix,a.independent,src,out],text=True,capture_output=True,check=True,timeout=25)
            assert list(map(int,z.stdout.split()))==[score,fail],(name,z,score,fail)
        row=dict(full,score=score,disconnected_days=fail,official_s=round(elapsed,7),independent=independently)
        p=result.with_suffix('.part-'+str(os.getpid()));p.write_text(json.dumps(row)+'\n');p.replace(result)
    finally:slot.put(c)
with ThreadPoolExecutor(max_workers=len(cpus)) as pool:
 for j,_ in enumerate(pool.map(run,range(a.start,a.stop)),1):
    if j%50==0:print(j,'/',a.stop-a.start,flush=True)
