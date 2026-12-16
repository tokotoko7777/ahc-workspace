#!/usr/bin/env python3
from pathlib import Path
from replay import replay
import argparse,csv,json,re,resource,subprocess,tempfile,time,hashlib
p=argparse.ArgumentParser()
for k in ['trace','solutions','solver','vis','out','save']:
    p.add_argument(k,type=lambda z:Path(z).resolve())
p.add_argument('--arms',nargs='+',default=['incumbent','deadw'])
p.add_argument('--cpu',type=int,default=3)
a=p.parse_args();a.save.mkdir(exist_ok=True,parents=True)
records=json.loads((a.trace/'manifest.json').read_text())
wr=None
with a.out.open('w') as fout, tempfile.TemporaryDirectory() as tmp:
    for j,r in enumerate(records):
        f=r['file'];inp=a.trace/'in'/f'{f}.txt';raw=inp.read_bytes()
        assert hashlib.sha256(raw).hexdigest()==r['input_sha']
        for arm in a.arms[::(-1 if j%2 else 1)]:
            out=a.solutions/(f+'.'+arm+'.0.out')
            keep=a.save/(f+'.'+arm)
            start=time.monotonic();u=resource.getrusage(resource.RUSAGE_CHILDREN)
            z=subprocess.check_output(['taskset','-c',str(a.cpu),a.solver,inp,out,keep],text=True,timeout=30)
            wall=time.monotonic()-start;v=resource.getrusage(resource.RUSAGE_CHILDREN)
            data={k:int(x) for k,x in re.findall(r'(\w+)=(-?\d+)',z)}
            assert len(data)>20 and replay(raw,out.read_bytes())[0]==data['base']
            state=r|dict(arm=arm,wall=round(wall,8),cpu=round(v.ru_stime-u.ru_stime+v.ru_utime-u.ru_utime,8))|data
            for k,filename in [('s','.single'),('p','.pair')]:
                file=Path(str(keep)+filename);bytes_=file.read_bytes()
                value=replay(raw,bytes_)[0]
                assert value==data['base']+data[k+'_best']
                assert subprocess.check_output([a.vis,inp,file],text=True,cwd=tmp,timeout=6).strip()==f'Score = {value}'
                state[k+'_hash']=hashlib.sha256(bytes_).hexdigest()
            if not wr:wr=csv.DictWriter(fout,list(state),lineterminator='\n');wr.writeheader()
            wr.writerow(state);fout.flush()
        print(j+1,len(records),flush=True)
