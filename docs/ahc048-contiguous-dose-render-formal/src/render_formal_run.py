#!/usr/bin/env python3
"""Score the exact frozen renderer, one pinned solver and verifier per CPU."""
import argparse,csv,hashlib,json,multiprocessing as MP,os,re,resource,subprocess,time
from pathlib import Path
from replay_bits import replay_bits
SOURCE='30240bbb08672330d56015de5482fa8b834fe82019cf8e0672ff27024d113756'
BINARY='6aff70d732a749a9250ae26b55e0c9ac2bdaf851417cf9897997f71b5591145f'
FIELDS='file seed input_sha worker status wall cpu legacy_us draw_us selected final_q cost ops pours error output_sha'.split()
def sha(b):return hashlib.sha256(b).hexdigest()
def job(core,cases,work,binary,vis,batch):
 os.sched_setaffinity(0,{core});assert os.sched_getaffinity(0)=={core}
 folder=work/f'worker-{core}';folder.mkdir()
 with (folder/'results.csv').open('w') as f:
  writer=csv.DictWriter(f,fieldnames=FIELDS,lineterminator='\n')
  writer.writeheader();f.flush()
  for idx,row in enumerate(batch):
   key=row['file'];inp=cases/(key+'.txt');raw=inp.read_bytes()
   assert sha(raw)==row['input_sha'],(key,'input integrity')
   rec={k:row[k] for k in ('file','seed','input_sha')}
   rec.update(worker=core,legacy_us=0,draw_us=0,selected=0,final_q=0,cost=0,ops=0,pours=0,error=0,output_sha='-')
   before=resource.getrusage(resource.RUSAGE_CHILDREN);start=time.perf_counter_ns()
   try:
    j=subprocess.run([binary,'render'],input=raw,capture_output=True,timeout=3.15)
    stdout,stderr=j.stdout,j.stderr
    rec['status']='ok' if j.returncode==0 else 'solver-exit'
   except subprocess.TimeoutExpired as e:
    stdout=e.stdout or b'';stderr=e.stderr or b''
    rec['status']='timeout'
   elapsed=(time.perf_counter_ns()-start)/1e9
   after=resource.getrusage(resource.RUSAGE_CHILDREN)
   rec['wall']=f'{elapsed:.9f}'
   rec['cpu']=f'{after.ru_utime+after.ru_stime-before.ru_utime-before.ru_stime:.9f}'
   out=folder/(key+'.out')
   out.write_bytes(stdout);(folder/(key+'.err')).write_bytes(stderr)
   rec['output_sha']=sha(stdout)
   if rec['status']=='ok':
    try:
     ind=replay_bits(raw,stdout)
     r=subprocess.run([vis,inp,out],cwd=folder,capture_output=True,check=True,timeout=10)
     s=re.fullmatch(rb'Score = (\d+)\s*',r.stdout)
     assert s and int(s[1])==ind[0] and int(re.search(rb' actual (\d+) use_fraction',stderr)[1])==ind[0]
     assert ind[1]>=1000 and ind[2]<=int(row['T']) and ind[6]==0 and abs(ind[8]-(ind[1]-1000))<1e-6
     for k in ('legacy_us','draw_us','selected','final_q'):
      rec[k]=int(re.search(rb'\b'+k.encode()+rb' (\d+)',stderr)[1])
     rec.update(cost=ind[0],pours=ind[1],ops=ind[2],error=f'{ind[-1]:.16g}')
     if elapsed>=3.0:rec['status']='wall-over-3'
    except (AssertionError,subprocess.SubprocessError,TypeError,ValueError) as e:
     rec['status']='validation-failed'
     (folder/(key+'.check-error')).write_text(repr(e)+'\n')
   writer.writerow(rec);f.flush()
   if rec['status']!='ok':
    print('case issue',core,key,rec['status'],flush=True)
   if (idx+1)%25==0 or idx+1==len(batch):print('cpu',core,'cases',idx+1,'of',len(batch),flush=True)
def main():
 p=argparse.ArgumentParser()
 p.add_argument('root',type=Path);p.add_argument('output',type=Path)
 p.add_argument('--cores',default='0,1,2,3,4,5,6')
 p.add_argument('--source',default=Path('run/render_only.cpp'),type=Path)
 p.add_argument('--binary',default=Path('bin/render_only'),type=Path)
 p.add_argument('--vis',default=Path('official/tools/target/release/vis'),type=Path)
 a=p.parse_args();a.root=a.root.resolve();a.output=a.output.resolve()
 assert sha(a.source.read_bytes())==SOURCE and sha(a.binary.read_bytes())==BINARY
 proof=json.loads((a.root/'preflight.json').read_text());assert proof['n']==2000 and proof['old_rank']==116
 rows=list(csv.DictReader((a.root/'verified-cases.csv').open()))
 assert [r['file'] for r in rows]==[f'{i:04d}' for i in range(2000)]
 cores=list(map(int,a.cores.split(',')));assert len(cores)==len(set(cores)) and set(cores)<=os.sched_getaffinity(0)
 a.output.mkdir(parents=True,exist_ok=False)
 meta=dict(cores=cores,input_count=len(rows),source_sha=SOURCE,binary_sha=BINARY,mode='render',
            controls='archived independently official-scored baseline; parallel wall diagnostic',start_ns=time.time_ns())
 (a.output/'run.json').write_text(json.dumps(meta,indent=2)+'\n')
 runners=[]
 for i,core in enumerate(cores):
  b=MP.Process(target=job,args=(core,a.root/'cases',a.output,a.binary.resolve(),a.vis.resolve(),rows[i::len(cores)]))
  b.start();runners.append(b)
 for b in runners:b.join()
 meta['end_ns']=time.time_ns()
 meta['worker_rc']=[b.exitcode for b in runners]
 (a.output/'run.json').write_text(json.dumps(meta,indent=2)+'\n')
 assert all(b.exitcode==0 for b in runners)
if __name__=='__main__': main()
