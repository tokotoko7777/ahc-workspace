import argparse,csv,hashlib,json,re,resource,subprocess,tempfile,time
from pathlib import Path
from verify_initial import replay
p=argparse.ArgumentParser()
for k in ('cohort','routes','vis','csv'):p.add_argument(k,type=lambda z:Path(z).resolve())
p.add_argument('arms',nargs='+');p.add_argument('--cpu',type=int,default=2)
a=p.parse_args()
rows=json.loads((a.cohort/'manifest.json').read_text());arms=[Path(z).resolve() for z in a.arms]
with tempfile.TemporaryDirectory() as t,a.csv.open('w') as h:
    writer=csv.DictWriter(h,fieldnames=list(rows[0])+['arm','rep','input_sequence_sha','output_sha','turns','score','wall_s','cpu_s','metrics'])
    writer.writeheader()
    for k,row in enumerate(rows):
        inp=a.cohort/'input'/(row['file']+'.txt');raw=inp.read_bytes();old=a.routes/(row['file']+'.route')
        assert hashlib.sha256(raw).hexdigest()==row['input_sha']
        base=hashlib.sha256(old.read_bytes()).hexdigest()
        rot=k%len(arms)
        for arm in arms[rot:]+arms[:rot]:
            t0=time.monotonic();b=resource.getrusage(resource.RUSAGE_CHILDREN)
            z=subprocess.run(['taskset','-c',str(a.cpu),arm,old],input=raw,capture_output=True,timeout=10,check=True)
            dt=time.monotonic()-t0;c=resource.getrusage(resource.RUSAGE_CHILDREN)
            cpu=c.ru_stime+c.ru_utime-b.ru_stime-b.ru_utime
            turns,score=replay(raw,z.stdout)
            out=Path(t)/'answer.out';out.write_bytes(z.stdout)
            y=subprocess.check_output([a.vis,inp,out],cwd=t,text=True,timeout=8).strip()
            assert y==f'Score = {score}'
            writer.writerow(row|dict(arm=arm.name,rep=0,input_sequence_sha=base,output_sha=hashlib.sha256(z.stdout).hexdigest(),turns=turns,score=score,
               wall_s=round(dt,8),cpu_s=round(cpu,8),metrics=z.stderr.decode().strip()))
        print(k+1,'/',len(rows),flush=True)
