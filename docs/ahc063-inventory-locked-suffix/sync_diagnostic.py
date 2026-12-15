#!/usr/bin/env python3
"""Exact geometry synchronization diagnostic, not timed solver acceptance."""
import csv,subprocess,tempfile,re,sys
from pathlib import Path
from benchmark import replay,sha
vis,inc,probe,case_dir,out=map(lambda x:Path(x).resolve(),sys.argv[1:])
with tempfile.TemporaryDirectory() as d,out.open('w') as f:
 root=Path(d);warm=root/'warm.txt';ans=root/'out.txt'
 wr=csv.writer(f,lineterminator='\n')
 wr.writerow('case seed N M C warm_cost candidate_cost joins geo_sync joins_already_sync replayed_steps safely_skippable_steps warm_sha256'.split())
 for r in csv.DictReader((case_dir/'meta.csv').open()):
  inp=case_dir/(r['file']+'.txt');data=inp.read_bytes()
  x=subprocess.run([inc],input=data,cwd=root,capture_output=True,check=True,timeout=2)
  base=replay(data,x.stdout)['cost']
  assert base==int(re.search(rb'^Cost = (\d+)$',x.stderr,re.M)[1])
  warm.write_bytes(x.stdout)
  z=subprocess.run([probe,warm,'1','350'],input=data,cwd=root,capture_output=True,check=True,timeout=1)
  new=replay(data,z.stdout)['cost']
  assert new<=base and new==int(re.search(rb'^Cost = (\d+)$',z.stderr,re.M)[1])
  ans.write_bytes(z.stdout)
  assert subprocess.run([vis,inp,ans],cwd=root,capture_output=True,check=True,timeout=5).stdout.strip()==f'Score = {new}'.encode()
  ctr=list(map(int,re.search(rb'^sync (.+)$',z.stderr,re.M)[1].split()))
  wr.writerow([r['file'],r['seed'],r['N'],r['M'],r['C'],base,new,*ctr,sha(warm)]);f.flush()

