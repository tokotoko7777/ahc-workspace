#!/usr/bin/env python3
"""Replay both frozen solvers on the same official case with alternating order."""
import argparse,csv,hashlib,json,os,re,resource,subprocess,sys,tempfile,time
from pathlib import Path
sys.dont_write_bytecode=True
from bench import replay
sha=lambda x:hashlib.sha256(x).hexdigest()
FILES="case seed N K T X input_sha arm score C Q M moves trace move_sha output_sha wall cpu legal within_limit reason stderr cpu_id".split()
p=argparse.ArgumentParser()
for n in ['vis','cases','meta','old','new','record','raw']:p.add_argument(n,type=Path)
p.add_argument('--shards',type=int,default=1);p.add_argument('--shard',type=int,default=0)
p.add_argument('--cpu',type=int,required=True)
p.add_argument('--serial-indices',type=Path)
a=p.parse_args()
assert a.cpu in os.sched_getaffinity(0) and 0<=a.shard<a.shards
os.sched_setaffinity(0,{a.cpu})
ref=list(csv.DictReader(a.meta.open()))
assert len(ref)==2000 and len({x['seed']for x in ref})==2000
serial=None if a.serial_indices is None else set(map(int,a.serial_indices.read_text().split()))
if serial is not None:assert a.shards==1 and serial
ar={k:getattr(a,k).resolve()for k in ('old','new')}
a.record.parent.mkdir(parents=True,exist_ok=True);a.raw.mkdir(parents=True,exist_ok=True)
old={}
if a.record.exists() and a.record.stat().st_size:
    with a.record.open() as f:
        rec=csv.DictReader(f);assert rec.fieldnames==FILES
        for r in rec:
            k=int(r['case']),r['arm'];assert k not in old and k[0]%a.shards==a.shard and None not in r and None not in r.values()
            old[k]=r
            j=ref[k[0]]
            data=(a.cases/f"{j['file']}.txt").read_bytes()
            buf=(a.raw/f"{r['case']}.{k[1]}.out").read_bytes()
            assert r['input_sha']==sha(data) and r['output_sha']==sha(buf) and int(r['cpu_id'])==a.cpu
fresh=not a.record.exists()or a.record.stat().st_size==0
with tempfile.TemporaryDirectory()as tp,a.record.open('a',newline='')as rows:
    w=csv.DictWriter(rows,fieldnames=FILES,lineterminator='\n')
    if fresh:w.writeheader();rows.flush()
    work=Path(tp)
    count=len(old)
    for i,r in enumerate(ref):
        if i%a.shards!=a.shard or (serial is not None and i not in serial):continue
        case=r['file'];assert int(case)==i
        src=(a.cases/(case+'.txt')).resolve();dat=src.read_bytes()
        assert list(map(int,dat.splitlines()[0].split()))==[int(r[k])for k in ['N','K','T']]
        roles=['old','new']if i%2==0 else ['new','old']
        for name in roles:
            if (i,name)in old:continue
            c0=resource.getrusage(resource.RUSAGE_CHILDREN);t0=time.perf_counter()
            note='';reason='';body=b'';score=C=Q=M=moves=digest=0;move_sha='';ok=0
            try:
                proc=subprocess.run([ar[name]],input=dat,capture_output=True,timeout=2.6)
                wall=time.perf_counter()-t0
                body=proc.stdout;note=proc.stderr.decode(errors='replace')
                if proc.returncode:reason=f'solver_return_{proc.returncode}'
            except subprocess.TimeoutExpired as e:
                wall=time.perf_counter()-t0
                body=e.stdout or b'';note=(e.stderr or b'').decode(errors='replace')
                reason='solver_timeout'
            c1=resource.getrusage(resource.RUSAGE_CHILDREN)
            cpu=c1.ru_utime+c1.ru_stime-c0.ru_utime-c0.ru_stime
            if not reason:
                try:
                    score,C,Q,M,moves,digest=replay(dat,body)
                    path=replay(dat,body,True)
                    move_sha=sha('\n'.join(','.join(map(str,v))for v in path).encode())
                    assert moves==int(r['X']) and moves<=int(r['T']) and score==C+Q,(moves,r['X'],r['T'],score)
                    if name=='new':
                        d=re.search(rb'^Q (.*)$',proc.stderr,re.M)
                        assert d
                        v=list(map(int,d[1].split()))
                        assert v[2]==score and v[3]==moves and v[-1]==digest
                    dst=work/'answer.txt';dst.write_bytes(body)
                    vi=subprocess.run([a.vis.resolve(),src,dst],cwd=work,capture_output=True,timeout=8)
                    assert vi.returncode==0 and vi.stdout.strip()==f'Score = {score}'.encode(),(vi.returncode,vi.stdout,vi.stderr)
                    ok=1
                except (AssertionError,ValueError,IndexError,subprocess.SubprocessError)as e:
                    reason=f'validation_{type(e).__name__}: {e}'
            within=int(wall<2.)
            if not within:reason=reason or 'wall_ge_2s'
            dest=a.raw/f'{case}.{name}.out';stage=dest.with_suffix('.tmp')
            stage.write_bytes(body);stage.replace(dest)
            row=dict(case=case,seed=r['seed'],N=r['N'],K=r['K'],T=r['T'],X=r['X'],input_sha=sha(dat),arm=name,
                score=score,C=C,Q=Q,M=M,moves=moves,trace=digest,move_sha=move_sha,output_sha=sha(body),
                wall=f'{wall:.9f}',cpu=f'{cpu:.9f}',legal=ok,within_limit=within,reason=reason,stderr=' ; '.join(note.splitlines()),cpu_id=a.cpu)
            w.writerow(row);rows.flush()
            count+=1
            if not ok or not within:print('FAILED',a.shard,case,name,reason,flush=True)
            if count%40==0:print('checkpoint',a.shard,count,flush=True)
    expect=2*sum(i%a.shards==a.shard and (serial is None or i in serial)for i in range(2000))
    assert count==expect,(count,expect)
    print('complete',a.shard,count)
