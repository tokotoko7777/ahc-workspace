#!/usr/bin/env python3
"""Original system-test evaluation for a frozen candidate, never a dev loop."""
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import argparse,hashlib,json,re,subprocess,queue,tempfile,time,resource
p=argparse.ArgumentParser()
for key in ('binary','vis','independent','inputs','out','scores'):
    p.add_argument(key,type=lambda s:Path(s).resolve())
p.add_argument('--cpu',required=True);p.add_argument('--start',type=int,default=0);p.add_argument('--end',type=int,default=2000)
a=p.parse_args()
a.out.mkdir(parents=True,exist_ok=True);a.scores.mkdir(parents=True,exist_ok=True)
sha=lambda x:hashlib.sha256(x).hexdigest()
binary=sha(a.binary.read_bytes());binding=a.out/'binary.txt'
if binding.exists():assert binding.read_text().strip()==binary
else:binding.write_text(binary+'\n')
workers=[int(x) for x in a.cpu.split(',')]; ready=queue.Queue()
for cpu in workers:ready.put(cpu)
def atomic_write(p,content):
    partial=p.with_suffix('.part');partial.write_text(json.dumps(content)+'\n');partial.replace(p)
def run(i):
    label=f'{i:04d}'; f=a.inputs/(label+'.txt')
    out=a.out/(label+'.out');dst=a.scores/(label+'.json')
    raw=f.read_bytes()
    if dst.exists():
        row=json.loads(dst.read_text())
        assert row['case']==label and row['input_sha']==sha(raw) and row['output_sha']==sha(out.read_bytes()) and row['independent']
        return
    cpu=ready.get()
    try:
        cmd=['taskset','-c',str(cpu)]
        start=time.monotonic()
        sol=subprocess.run([*cmd,a.binary],input=raw,capture_output=True,check=True,timeout=8)
        wall=time.monotonic()-start
        assert wall<6,(label,wall)
        out.write_bytes(sol.stdout)
        with tempfile.TemporaryDirectory() as work:
            start=time.monotonic()
            vis=subprocess.run([*cmd,a.vis,f,out],cwd=work,text=True,capture_output=True,check=True,timeout=30)
            score_seconds=time.monotonic()-start
            mo=re.fullmatch(r'Score = (\d+)\s*',vis.stdout)
            assert mo and int(mo.group(1))>0,(label,vis.stdout)
            official=int(mo[1])
        independent=subprocess.run([*cmd,a.independent,f,out],text=True,capture_output=True,check=True,timeout=30)
        score,disc=map(int,independent.stdout.split())
        assert official==score and disc==0,(label,official,score,disc)
        row=dict(case=label,input_sha=sha(raw),output_sha=sha(sol.stdout),wall_s=round(wall,8),
                 diag=sol.stderr.decode().strip(),score=score,disconnected_days=disc,
                 official_s=round(score_seconds,7),independent=True)
        atomic_write(dst,row)
    finally:ready.put(cpu)
with ThreadPoolExecutor(max_workers=len(workers)) as ex:
    for done,_ in enumerate(ex.map(run,range(a.start,a.end)),1):
        if done%50==0:print(f'{done}/{a.end-a.start}',flush=True)
