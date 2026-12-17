import argparse,csv,hashlib,os,re,subprocess,sys,time
from pathlib import Path
p=Path(__file__).resolve().parent.parent
sys.path.insert(0,str(p/'local'))
from verify import audit,witness,read_board
a=argparse.ArgumentParser()
a.add_argument('data',type=Path);a.add_argument('dest',type=Path)
a.add_argument('--count',type=int,default=300);a.add_argument('--start',type=int,default=0)
a.add_argument('--exact',type=int,default=0);a.add_argument('--baseline',type=Path)
q=a.parse_args()
root=q.data.resolve();dest=q.dest.resolve();dest.mkdir(parents=True)
h=lambda b:hashlib.sha256(b).hexdigest()
tester=p/'official/target/release/tester'
with (dest/'compare.csv').open('w') as fout:
    out=None
    if q.baseline:q.baseline=q.baseline.resolve()
    for k,row in enumerate(csv.DictReader((root/'meta.csv').open())):
        if k<q.start:continue
        if k>=q.start+q.count:break
        idx=row['idx'];inp=(root/'in'/f'{idx}.txt');b=inp.read_bytes()
        n,*_=read_board(b);bpublic=b'\n'.join(b.splitlines()[:n+1])+b'\n'
        assert h(b)==row['input_sha']
        pp=dest/f'{idx}.base-plan'
        if q.baseline:
            pp.write_bytes((q.baseline/f'{idx}.old.plan').read_bytes())
        else:
            pp.write_bytes(subprocess.run([p/'build/snapshot'],input=bpublic,capture_output=True,check=True,timeout=3).stdout)
        env=os.environ|dict(AHC054_CACHED_PLAN=str(pp))
        if k<q.start+q.exact:env|=dict(AHC054_BASIS_EXACT='1')
        before=time.perf_counter()
        s=subprocess.run([p/'build/basis'],input=bpublic,capture_output=True,check=True,env=env,timeout=50)
        search_wall=time.perf_counter()-before
        (dest/f'{idx}.plan-stderr').write_bytes(s.stderr)
        struct=s.stderr.split()
        assert len(struct)==12 and struct[0]==b'STRUCT'
        data=dict(zip('leaf_pool basis_pool leaf_runs basis_runs leaf_shared basis_shared checked visits rays leaf_cell basis_cell'.split(),struct[1:],strict=True))
        data={k:v.decode() for k,v in data.items()}
        plans={r.split()[0].decode():r.split()[1:] for r in s.stdout.splitlines()}
        assert set(plans)=={'old','leaf','basis'}
        print(idx,*map(lambda k:f'{k}={data[k]}',('basis_pool','basis_runs','basis_cell')),end=':',flush=True)
        order=list(plans);i=k%len(order);order=order[i:]+order[:i]
        if k&1:order.reverse()
        for arm in order:
            raw=plans[arm];cells=raw.pop()
            assert len(cells)==n*n
            (dest/f'{idx}.{arm}.plan').write_bytes(cells+b'\n')
            et=os.environ|dict(AHC054_CACHED_PLAN=str(dest/f'{idx}.{arm}.plan'))
            t=time.perf_counter()
            o=subprocess.run([tester,p/'build/m0'],input=b,env=et,check=True,timeout=5,capture_output=True)
            dt=time.perf_counter()-t
            score=re.search(rb'^Score = (\d+)$',o.stderr,re.M);assert score
            of=dest/f'{idx}.{arm}.out';of.write_bytes(o.stdout)
            r=subprocess.run([p/'build/replay',inp,of],check=True,capture_output=True,timeout=15,
                  env=os.environ|dict(AHC054_REPLAY_METRICS='1',AHC054_REPLAY_PROTOCOL='1'))
            moves,planted,pathlength,live,draws=map(int,r.stdout.split());assert int(score[1])==moves>0
            H,_=audit(b,[c==49 for c in cells],o.stdout,r.stderr,{},arm)
            assert len(H)==moves and int(raw[0])==pathlength
            diag=next(t for t in r.stderr.splitlines() if t.startswith(b'D '))
            detail=tuple(map(int,diag.split()[1:]))
            x=row|dict(arm=arm,moves=moves,draws=draws,planted=planted,wall_s=round(dt,9),
                       search_wall=round(search_wall,9),out_sha=h(o.stdout),plan_sha=h(cells)) \
                 |dict(zip('pathlength gaps open stretch choice pred_sum pred_n'.split(),map(int,raw),strict=True)) \
                 |dict(zip('goal_reveal spine_steps max_spine_edge unique_edges longest_run reverses'.split(),detail,strict=True))|data
            if out is None:out=csv.DictWriter(fout,fieldnames=list(x),lineterminator='\n');out.writeheader()
            out.writerow(x);fout.flush();print(f'{arm}:{moves}',end=' ',flush=True)
        print(flush=True)
