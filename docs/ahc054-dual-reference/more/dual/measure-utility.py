import argparse,csv,hashlib,os,re,subprocess,sys
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/'local'))
from verify import read_board,audit,wall_commands
p=argparse.ArgumentParser()
p.add_argument('cohort',type=Path);p.add_argument('dest',type=Path)
p.add_argument('--count',type=int,default=24);p.add_argument('--start',type=int,default=0)
p.add_argument('--order-witness',type=int,default=0)
p.add_argument('--unstrat',action='store_true')
p.add_argument('--reference-from',type=Path)
p.add_argument('--study',default='dual-study')
a=p.parse_args()
work=a.dest.resolve();work.mkdir(parents=True)
src=a.cohort.resolve()
REPLAY=ROOT/'build/replay';TESTER=ROOT/'official/target/release/tester'
sha=lambda b:hashlib.sha256(b).hexdigest()
with (work/'compare.csv').open('w') as f:
  out=None
  for i,row in enumerate(csv.DictReader((src/'meta.csv').open())):
    if i<a.start:continue
    if i>=a.start+a.count:break
    idx=row['idx'];inp=(src/'in'/(idx+'.txt'));b=inp.read_bytes()
    assert sha(b)==row['input_sha'];n,s,g,original=read_board(b)
    public=b'\n'.join(b.splitlines()[:n+1])+b'\n'
    start=b'0 %d\n1 0 %d\n'%(n//2,n//2)
    masks={}
    for name,cmd in (('old','incumbent'),('shadow','more-none')):
        if a.reference_from:
            mask=(a.reference_from/f'{idx}.{name}.plan').read_bytes().strip()
        else:
            pre=subprocess.run([ROOT/'build'/cmd],input=public+start,check=True,timeout=4,capture_output=True)
            block=wall_commands(pre.stdout,n)
            assert len(block)==1 and block[0] is not None
            mask=bytes(49 if v and j not in block[0] else 48 for j,v in enumerate(original))
        assert len(mask)==n*n and mask[s]==49 and mask[g]==49
        masks[name]=mask
    d=public+b'\n'.join(masks.values())+b'\n'
    env=os.environ|({'AHC054_DUAL_UNSTRAT':'1'} if a.unstrat else {})
    r=subprocess.run([ROOT/'build'/a.study],input=d,env=env,check=True,timeout=38,capture_output=True)
    m=re.search(rb'^DUAL (.*)$',r.stderr,re.M);assert m
    meta=dict(zip('old_pool new_pool fict_evals fict_visits fict_rays finalists_win_old_lose_shadow finalists_negative_lower_both finalists_shadow_large_drop'.split(),
                  map(int,m[1].split()),strict=True))
    outm=dict(tuple(line.split()) for line in r.stdout.splitlines())
    assert outm[b'old']==masks['old'] and outm[b'shadow']==masks['shadow']
    ordercheck=i<a.start+a.order_witness
    if ordercheck:
        rcheck=subprocess.run([ROOT/'build'/a.study],input=d,env=env|{'AHC054_DUAL_REVERSE_WITNESS':'1'},
                  check=True,timeout=38,capture_output=True)
        assert r.stdout==rcheck.stdout,(i,r.stderr,rcheck.stderr)
    vals={}
    for name,mask in outm.items():
        name=name.decode()
        assert len(mask)==n*n and set(mask)<={48,49}
        fname=work/f'{idx}.{name}.plan';fname.write_bytes(mask+b'\n')
        if mask in vals:result=vals[mask]
        else:
            et=os.environ|dict(AHC054_CACHED_PLAN=str(fname))
            x=subprocess.run([TESTER,ROOT/'build/m0'],input=b,env=et,check=True,timeout=5,capture_output=True)
            score=re.search(rb'^Score = (\d+)$',x.stderr,re.M);assert score
            fo=work/f'{idx}.{name}.out';fo.write_bytes(x.stdout)
            v=subprocess.run([REPLAY,inp,fo],check=True,capture_output=True,timeout=12,
                env=os.environ|dict(AHC054_REPLAY_METRICS='1',AHC054_REPLAY_PROTOCOL='1'))
            moves,planted,path,live,draws=map(int,v.stdout.split())
            assert moves==int(score[1])>0
            exact,_=audit(b,[c==49 for c in mask],x.stdout,v.stderr,{},name)
            assert len(exact)==moves
            dyn=next(line for line in v.stderr.splitlines() if line.startswith(b'D '))
            result=dict(score=moves,path=path,planted=planted,draws=draws,output_sha=sha(x.stdout))
            result|=dict(zip('goal_reveal spine_steps max_edge unique_edges longest_run reversals'.split(),map(int,dyn.split()[1:]),strict=True))
            vals[mask]=result
        detail=row|dict(arm=name,order_witness=ordercheck,plan_sha=sha(mask),fixed=True,stratified=not a.unstrat)|result|meta
        if out is None:
            out=csv.DictWriter(f,fieldnames=list(detail),lineterminator='\n');out.writeheader()
        out.writerow(detail);f.flush()
    print(idx,*[f'{x.decode()}={vals[mask]["score"]}' for x,mask in outm.items()],
          f'paired_fraction={meta["finalists_win_old_lose_shadow"]}',
          f'permutation={ordercheck}',flush=True)
