#!/usr/bin/env python3
"""Run all paired arms for one case under the lock, then yield to other tasks."""
from pathlib import Path
import argparse,csv,fcntl,hashlib,json,re,resource,subprocess as sp,os,shlex,time
from replay import replay
p=argparse.ArgumentParser()
p.add_argument('roles',nargs='+')
p.add_argument('--arm',action='append',required=True)
p.add_argument('--output',type=Path,required=True)
p.add_argument('--limit',type=int)
p.add_argument('--skip',type=int,default=0)
p.add_argument('--cpu',type=int,default=8)
p.add_argument('--cases-root',type=Path,default=Path('run'))
p.add_argument('--scorer',type=Path,default=Path('run/native/exact-target/release/vis'))
p.add_argument('--lock',type=Path,default=Path('../ahc-research-recovery-20261217/benchmark.lock'))
p.add_argument('--capture',type=Path)
a=p.parse_args()
arms=[(s.split('=',1)[0],shlex.split(s.split('=',1)[1])) for s in a.arm]
scorer=a.scorer.resolve()
root=a.cases_root.resolve()
assert scorer.is_file()
assert a.skip>=0 and (a.limit is None or a.limit>a.skip)
assert os.sched_getaffinity(0)=={a.cpu}, os.sched_getaffinity(0)
sha=lambda b:hashlib.sha256(b).hexdigest()
cpu=lambda : sum(resource.getrusage(resource.RUSAGE_CHILDREN)[:2])
fields='role file seed d supply arm score area early placed wall_ms cpu_ms valid out_sha256 inp_sha256 diag'
work=a.output.resolve().parent/('.verify-'+a.output.stem)
work.mkdir(exist_ok=False)
out=work/'out.txt'
if a.capture:a.capture.mkdir(parents=True,exist_ok=False)
with a.lock.open('rb') as lock, a.output.open('x',newline='') as f:
    print('matched case lock',os.fstat(lock.fileno()).st_ino,'judge',scorer.name,flush=True)
    w=csv.DictWriter(f,fieldnames=fields.split(),lineterminator='\n');w.writeheader()
    for role in a.roles:
        cases=root/role
        rows=json.loads((cases/'manifest.json').read_text())
        for z,q in enumerate(rows[a.skip:a.limit],a.skip):
            file=cases/(q['file']+'.txt')
            body=file.read_bytes()
            digest=sha(body);assert digest==q['input_sha']
            order=arms[z%len(arms):]+arms[:z%len(arms)]
            rec={}
            fcntl.flock(lock,fcntl.LOCK_EX)
            try:
                for arm,cmd in order:
                    tc=cpu();tw=time.perf_counter_ns()
                    r=sp.run(cmd,input=body,capture_output=True,timeout=2.2)
                    wall=(time.perf_counter_ns()-tw)/1e6; dt=(cpu()-tc)*1000
                    assert r.returncode==0 and wall<2000,(role,q['file'],arm,r.returncode,wall,r.stderr[-400:])
                    score,area,early,placed=replay(body,r.stdout)
                    if m:=re.search(rb'\barea=(\d+)',r.stderr):
                        assert area==int(m[1]),(arm,area,r.stderr)
                    out.write_bytes(r.stdout)
                    j=sp.run([scorer,file,out],cwd=work,capture_output=True,timeout=4)
                    assert j.returncode==0 and j.stdout==f'Score = {score}\n'.encode(), (score,j.stdout,j.stderr)
                    if a.capture:(a.capture/(role+'.'+q['file']+'.'+arm+'.txt')).write_bytes(r.stdout)
                    rec[arm]=score
                    w.writerow(dict(role=role,file=q['file'],seed=q['seed'],d=q['d'],supply=q['supply'],
                         arm=arm,score=score,area=area,early=early,placed=placed,wall_ms=f'{wall:.4f}',
                         cpu_ms=f'{dt:.4f}',valid=1,out_sha256=sha(r.stdout),inp_sha256=digest,
                         diag=r.stderr.decode().replace('\n',';').rstrip(';')))
                f.flush()
            finally:fcntl.flock(lock,fcntl.LOCK_UN)
            print(role,q['file'],rec,flush=True)
            # Give queued measurement lanes an opportunity before reacquiring.
            time.sleep(0.06)
