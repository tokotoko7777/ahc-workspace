#!/usr/bin/env python3
from pathlib import Path
import csv,argparse,math,json,hashlib,re,subprocess,os
from render_replay import replay_rgb
p=argparse.ArgumentParser();p.add_argument('dst',type=Path);p.add_argument('cohorts',nargs=3,type=Path)
a=p.parse_args();a.dst.mkdir(parents=True,exist_ok=False);assert os.sched_getaffinity(0)=={6}
bench=Path('bin/path_capacity').resolve();vis=Path('official/tools/target/release/vis').resolve()
proof=[]
for (wantK,q),group in zip([(4,95),(13,28),(20,19)],a.cohorts,strict=True):
 for r in csv.DictReader((group/'meta.csv').open()):
  f=(group/'in'/(r['file']+'.txt')).resolve();b=f.read_bytes()
  assert hashlib.sha256(b).hexdigest()==r['sha256']
  n,k,h,T,D=map(int,b.splitlines()[0].split());assert n==20 and k==wantK and h==1000
  colors=[tuple(map(float,z.split())) for z in b.splitlines()[1:k+1]]
  v=subprocess.run([bench,str(q)],input=b,capture_output=True,check=True,timeout=8)
  out=(a.dst/(group.name+'.out')).resolve();out.write_bytes(v.stdout)
  (a.dst/(group.name+'.err')).write_bytes(v.stderr)
  z=subprocess.run([vis,f,out],cwd=a.dst,capture_output=True,check=True,timeout=8)
  obj=re.fullmatch(rb'Score = (\d+)\s*',z.stdout)
  s,exact=replay_rgb(b,v.stdout)
  assert obj and int(obj[1])==s[0]
  actual_max=0.
  used=[0]*k;calls=[0]*k
  w=(q//3,(q+1)//3,q-q//3-(q+1)//3)
  for i,x in enumerate(exact):
   ids=[(i+j)%k for j in range(3)]
   want=tuple(sum(colors[c][a]*x0 for c,x0 in zip(ids,w,strict=True))/q for a in range(3))
   actual_max=max(actual_max,max(abs(a-b) for a,b in zip(x,want,strict=True)))
   for c,u in zip(ids,w,strict=True):
    assert u<=q-used[c]%q
    calls[c]+=1;used[c]+=u
  assert len(exact)==h and actual_max<1e-10
  starts=sum(-(-u//q) for u in used);empty=sum(u//q for u in used)
  opening=sum(calls);cut=opening-empty;reset=starts-k
  vops=v.stdout.splitlines()[2*n-1:]
  walls=sum(z.startswith(b'4 ') for z in vops)
  assert (opening+cut+reset)==walls and s[1]==starts and s[2]==h+s[1]+walls and s[2]<=T
  assert len(used)==sum(u>0 for u in used) and abs(s[8]-(s[1]-h))<1e-7
  meta={k:int(x) for k,x in (d.split('=') for d in v.stderr.decode().split())}
  assert meta['q']==q and meta['tubes']==k and meta['mixed']==h and meta['ops']==s[2] and meta['pours']==starts
  proof.append(dict(Q=q,K=k,spine=meta['spine'],served=h,strands_cells=q*k,official_independent_same=True,
                    component_max_difference=actual_max,ops=s[2],pours=s[1],walls=walls,
                    seam_opens=opening,seam_cuts=cut,refill_detachments=reset,end_mass=s[8],input_sha=r['sha256'],
                    output_sha=hashlib.sha256(v.stdout).hexdigest(),case_seed=r['seed']))
  print(proof[-1],flush=True)
(a.dst/'capacity.json').write_text(json.dumps(proof,indent=2)+'\n')
