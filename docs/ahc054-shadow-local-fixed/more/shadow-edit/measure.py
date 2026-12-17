import argparse,csv,hashlib,os,re,subprocess,sys
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/'local'))
from verify import read_board,audit,wall_commands
p=argparse.ArgumentParser()
p.add_argument('cohort',type=Path);p.add_argument('dest',type=Path)
p.add_argument('--count',type=int,default=6);p.add_argument('--start',type=int,default=0)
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
    intro=b'0 %d\n1 0 %d\n'%(n//2,n//2)
    pre=subprocess.run([ROOT/'build/more-none'],input=public+intro,check=True,timeout=4,capture_output=True)
    block=wall_commands(pre.stdout,n)
    assert len(block)==1 and block[0] is not None
    shadow=bytes(49 if v and j not in block[0] else 48 for j,v in enumerate(original))
    np=subprocess.run([ROOT/'build/shadow-edit'],input=public+shadow+b'\n',check=True,timeout=40,capture_output=True)
    v=re.search(rb'^LOCAL (.*)$',np.stderr,re.M);assert v
    stats=dict(zip('leaf_pool exchange_pool leaf_evals exchange_evals leaf_preserved exchange_preserved visits rays'.split(),map(int,v[1].split()),strict=True))
    masks=dict(tuple(r.split())for r in np.stdout.splitlines())
    assert list(masks)[0]==b'shadow' and masks[b'shadow']==shadow
    found={}
    baseline=None
    for arm,mask in masks.items():
      arm=arm.decode()
      raw_changes=sum(x!=y for x,y in zip(shadow,mask,strict=True))
      assert raw_changes in (0,2) and len(mask)==n*n
      plan_path=work/f'{idx}.{arm}.plan';plan_path.write_bytes(mask+b'\n')
      if mask not in found:
        e=os.environ|dict(AHC054_CACHED_PLAN=str(plan_path))
        r=subprocess.run([TESTER,ROOT/'build/m0'],input=b,env=e,check=True,timeout=6,capture_output=True)
        score=re.search(rb'Score = (\d+)',r.stderr);assert score
        o=work/f'{idx}.{arm}.out';o.write_bytes(r.stdout)
        t=subprocess.run([REPLAY,inp,o],check=True,capture_output=True,timeout=10,
            env=os.environ|dict(AHC054_REPLAY_METRICS='1',AHC054_REPLAY_PROTOCOL='1'))
        N,plants,length,actions,turns=map(int,t.stdout.split())
        assert N==int(score[1])>0
        H,_=audit(b,[u==49 for u in mask],r.stdout,t.stderr,{},arm);assert len(H)==N
        D=next(k for k in t.stderr.splitlines()if k.startswith(b'D '))
        found[mask]=(H,dict(score=N,real_dist=length,trees=plants,actions=actions,draws=turns,out_sha=sha(r.stdout))|
            dict(zip('reveal spine_steps maxedge active longest reversals'.split(),map(int,D.split()[1:]),strict=True)))
      H,vector=found[mask]
      if baseline is None:baseline=H
      shared=next((i for i,(x,y) in enumerate(zip(H,baseline)) if x!=y),min(len(H),len(baseline)))
      q=row|dict(arm=arm,changes=raw_changes,prefix_match=shared,plan_sha=sha(mask))|vector|stats
      if out is None:out=csv.DictWriter(f,fieldnames=list(q),lineterminator='\n');out.writeheader()
      out.writerow(q);f.flush()
    print(idx,*[f'{a.decode()}:{found[m][1]["score"]}'for a,m in masks.items()],flush=True)
