#!/usr/bin/env python3
"""Paired interleaved official interactive trials. Offline data consumed after exit only."""
import argparse,os,re,subprocess,json,gzip,csv,time
from pathlib import Path
from hashlib import sha256
from independent import score
from verify_path_certificate import mst
from validate_reuse import verify_late
root=Path(__file__).resolve().parent.parent
def decode(data,out,err,wall):
    det=score(data,out)
    reported=re.findall(rb'^Score = (\d+)$',err,re.M)
    assert reported==[str(det['score']).encode()] and det['score']>0 and wall<2.0,(reported,det,wall)
    ex=verify_late(data,out,err)
    assert det['exact_small']+ex['subset_small']==det['eligible_small']
    z=err.decode().strip().splitlines()
    def field(tag,d=None,fn=int):
        found=[x.split()[1:] for x in z if x.startswith(tag+' ')]
        if not found and d is not None:return d
        assert len(found)==1,(tag,found)
        return [fn(v) for v in found[0]]
    n,m,q,l,w=map(int,data.splitlines()[0].split())
    sizes=list(map(int,data.splitlines()[1].split()))
    xy=[tuple(map(int,r.split())) for r in data.splitlines()[n+2:]]
    assert len(xy)==n and len(sizes)==m
    init=field('IQINIT');assert sorted(init)==list(range(n))
    def group_stats(lst):
        k=0; total=small=0
        for s in sizes:
            v=lst[k:k+s];k+=s
            part=sum(length for _,_,length in mst(v,xy))
            total+=part
            if s<=l:small+=part
        return total,small
    before,small=group_stats(init)
    transcript=out.splitlines();j=transcript.index(b'!')
    lines=transcript[j+1:];idx=0;final=[]
    for s in sizes:
        final.extend(map(int,lines[idx].split()));idx+=s
    after,sm_final=group_stats(final)
    assert after<=det['score'] and j==det['queries']<=400 and idx==n
    cover,scope=field('IRSCOPE')
    early,samples,active,ineq,early_us=field('IREARLY',[0]*5)
    cap,pivots,bank,first,last,prep,select,io=field('IQPLAN',[-1]*8)
    group=field('IRGROUP',[0]*19,float)
    early_hash=sha256(b'\n'.join(transcript[:early])).hexdigest()
    h0=sha256(str(init).encode()).hexdigest()
    diag='; '.join(r for r in z if not r.startswith('IQINIT '))
    return dict(**det,**ex,cover=cover,scope=scope,early=early,cap=cap,samples=samples,active=active,
                 ineq=ineq,early_us=early_us,pivots=pivots,bank=bank,first_us=first,last_us=last,prep=prep,
                 select=select,io=io,initial=before,init_small=small,final_mst=after,final_small=sm_final,
                 initial_hash=h0,early_hash=early_hash,output_sha=sha256(out).hexdigest(),wall=f'{wall:.7f}',
                 solver_cpu=field('D2_SOLVER_CPU',fn=float)[0],regions=int(group[4]),commits=int(group[7]),diag=diag)
def main():
    p=argparse.ArgumentParser()
    p.add_argument('split');p.add_argument('study');p.add_argument('arms',nargs='+')
    p.add_argument('--shards',type=int,default=1);p.add_argument('--shard',type=int,default=0)
    p.add_argument('--qualifying',action='store_true')
    p.add_argument('--strict-pair',nargs=2)
    p.add_argument('--match',nargs=2,metavar=('ACTIVE','SHADOW'))
    x=p.parse_args()
    assert len(set(x.arms))==len(x.arms)
    base=root/'dev'/x.split
    study=x.study+'-'+x.split+('' if x.shards==1 else f'-{x.shard}')
    save=root/'raw'/study;save.mkdir(exist_ok=True,parents=True)
    path=root/'results'/(study+'.csv');path.parent.mkdir(exist_ok=True)
    binaries={a:root/'bin'/a for a in x.arms}
    stamp=dict(arms={a:sha256(b.read_bytes()).hexdigest() for a,b in binaries.items()},
        tools={f:sha256((root/f).read_bytes()).hexdigest() for f in ('official/tester','bin/solver_time','tests/run_cases.py')},
        manifest=sha256((base/'manifest.json').read_bytes()).hexdigest(),affinity=sorted(os.sched_getaffinity(0)))
    record=save/'run.json'
    if record.is_file():assert json.loads(record.read_text())==stamp
    else:record.write_text(json.dumps(stamp,indent=2)+'\n')
    prev={(r['file'],r['arm']):r for r in csv.DictReader(path.open())} if path.is_file() else {}
    fmt=None
    with path.open('a',newline='') as f:
        for i,r in enumerate(json.loads((base/'manifest.json').read_text())['rows']):
            if i%x.shards!=x.shard or (x.qualifying and r['cover']*2<800):continue
            data=(base/'in'/(r['file']+'.txt')).read_bytes();inp=sha256(data).hexdigest()
            assert r['sha256']==inp
            k=(i//2)%len(x.arms)
            cases={}
            order=(x.arms[k:]+x.arms[:k])[::(1 if i%2==0 else -1)]
            if x.match:
                act,sha=x.match
                if order.index(sha)<order.index(act):
                    i1=order.index(sha);i2=order.index(act)
                    order[i1],order[i2]=order[i2],order[i1]
            for a in order:
                if (r['file'],a) in prev:
                    cases[a]=prev[(r['file'],a)]
                    assert cases[a]['input_sha']==inp
                    continue
                env=None
                if x.match and a==sha:
                    env=os.environ.copy()
                    env['AHC045_MATCHED_EARLY']=str(cases[act]['early'])
                tic=time.monotonic()
                v=subprocess.run([root/'official/tester',root/'bin/solver_time',binaries[a]],input=data,capture_output=True,timeout=2.4,env=env)
                wall=time.monotonic()-tic
                for ext,z in [('out',v.stdout),('log',v.stderr)]:
                    (save/(r['file']+'-'+a+'.'+ext+'.gz')).write_bytes(gzip.compress(z,compresslevel=3,mtime=0))
                assert v.returncode==0,(study,a,r['file'],v.stderr[-1100:])
                d=decode(data,v.stdout,v.stderr,wall)
                row=dict(file=r['file'],seed=r['seed'],m=r['M'],l=r['L'],w=r['W'],arm=a,input_sha=inp,**d)
                cases[a]=row
                if fmt is None:
                    fmt=csv.DictWriter(f,fieldnames=list(row.keys()),lineterminator='\n')
                    if not prev:fmt.writeheader()
                fmt.writerow(row);f.flush()
            if x.match:
                u,v=cases[act],cases[sha]
                assert u['early_hash']==v['early_hash'] and int(u['early'])==int(v['early'])
            if x.strict_pair:
                u,v=(cases[g] for g in x.strict_pair)
                assert u['early_hash']==v['early_hash'] and int(u['early'])==int(v['early'])
            print(study,r['file'],' '.join(f"{k}: {v['score']}/{v['early']}/{v['initial']}" for k,v in cases.items()),flush=True)
if __name__=='__main__':main()
