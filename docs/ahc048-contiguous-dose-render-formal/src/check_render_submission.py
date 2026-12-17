#!/usr/bin/env python3
from pathlib import Path
import argparse,csv,hashlib,json,os,re,subprocess,time
from replay_bits import replay_bits
p=argparse.ArgumentParser();p.add_argument('out',type=Path);a=p.parse_args()
d=a.out.resolve();d.mkdir(parents=True,exist_ok=False)
assert os.sched_getaffinity(0)=={6}
bin=Path('bin/render_submit').resolve();vis=Path('official/tools/target/release/vis').resolve()
results={}
for name,desired in [('renderprobehi',1),('renderprobeshort',0)]:
 f=Path('run',name,'in','0000.txt').resolve();b=f.read_bytes()
 t=time.perf_counter()
 r=subprocess.run([bin],input=b,capture_output=True,check=True,timeout=3)
 w=time.perf_counter()-t
 assert w<3
 out=d/(name+'.out');out.write_bytes(r.stdout);(d/(name+'.err')).write_bytes(r.stderr)
 z=subprocess.run([vis,f,out],capture_output=True,check=True,cwd=d,timeout=8)
 m=re.fullmatch(rb'Score = (\d+)\s*',z.stdout);assert m
 s=replay_bits(b,r.stdout)
 assert s[0]==int(m[1])
 select=int(re.search(rb' selected (\d+) ',r.stderr)[1]);assert select==desired
 report=Path('run/render-formal/probes',name,'worker-6/results.csv')
 orig=next(x for x in csv.DictReader(report.open()) if x['file']=='0000')
 dig=hashlib.sha256(r.stdout).hexdigest()
 results[name]=dict(no_cli=True,selected=select,cost=s[0],prior_explicit_cli_cost=int(orig['cost']),
       byte_equal_to_prior_explicit=dig==orig['output_sha'],wall=w,sha=dig)
(d/'smoke.json').write_text(json.dumps(results,indent=2)+'\n')
print(json.dumps(results,indent=2))
