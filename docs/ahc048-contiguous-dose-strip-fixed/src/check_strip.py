#!/usr/bin/env python3
from pathlib import Path
import argparse,csv,hashlib,re,subprocess,math,json
from replay_bits import replay_bits
p=argparse.ArgumentParser()
p.add_argument('dst',type=Path);p.add_argument('cohorts',nargs='+',type=Path)
p.add_argument('--bin',type=Path,default=Path('bin/strip_fixed'))
p.add_argument('--vis',type=Path,default=Path('official/tools/target/release/vis'))
a=p.parse_args()
a.dst.mkdir(parents=True,exist_ok=False)
vis=a.vis.resolve()
with (a.dst/'score.tsv').open('w') as table:
 print('cohort\tcase\tseed\tK\tT\tD\tmode\tcost\tpours\tops\tactive\tmixed\tq\terror\tsha256',file=table)
 for d in a.cohorts:
  for r in csv.DictReader((d/'meta.csv').open()):
   tag=d.name+'.'+r['file'];pref=a.dst/tag
   inp=(d/'in'/(r['file']+'.txt')).resolve();data=inp.read_bytes()
   assert hashlib.sha256(data).hexdigest()==r['sha256']
   run=subprocess.run([a.bin,pref],input=data,capture_output=True,check=True,timeout=12)
   out=run.stdout.decode().splitlines();assert len(out)==6
   assert not run.stderr,run.stderr
   old=None
   for row in out:
    mode,*parts=row.split()
    if parts[0]=='overbudget':
     assert int(parts[1])>int(r['T'])
     print(d.name,r['file'],r['seed'],r['K'],r['T'],r['D'],mode,'overbudget','-',parts[1],'-','-','-','-','-',sep='\t',file=table,flush=True)
     continue
    pours,ops,active,mixed,q,cost=map(int,parts)
    ans=Path(str(pref)+'.'+mode+'.out').resolve();b=ans.read_bytes()
    s=replay_bits(data,b)
    v=subprocess.run([vis,inp,ans],capture_output=True,check=True,cwd=a.dst,timeout=8)
    m=re.fullmatch(rb'Score = (\d+)\s*',v.stdout)
    assert m and s[:3]==(int(m[1]),pours,ops) and cost==s[0],(tag,mode,parts,s,v.stdout)
    e=s[-1]
    if mode=='old':old=(cost,pours,e)
    assert old
    assert math.isclose(e,old[2],abs_tol=1e-8,rel_tol=0.0),(tag,mode,e,old)
    if mode=='reserve':assert old[:2]==(cost,pours)
    if mode in ('direct','compact','moving','movingcompact'):
     assert pours+active==old[1] and cost+int(r['D'])*active==old[0],(tag,mode,old,cost,active)
    print(d.name,r['file'],r['seed'],r['K'],r['T'],r['D'],mode,cost,pours,ops,active,mixed,q,f'{e:.15g}',hashlib.sha256(b).hexdigest(),sep='\t',file=table,flush=True)
   print(tag,'verified',flush=True)
