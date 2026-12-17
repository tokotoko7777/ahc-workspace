#!/usr/bin/env python3
import argparse,csv,hashlib,json,os,resource
from pathlib import Path
from render_formal_run import job,SOURCE,BINARY
p=argparse.ArgumentParser();p.add_argument('out',type=Path);p.add_argument('cohorts',nargs='+',type=Path)
a=p.parse_args();assert os.sched_getaffinity(0)=={6}
exe=Path('bin/render_only').resolve();src=Path('run/render_only.cpp')
assert hashlib.sha256(exe.read_bytes()).hexdigest()==BINARY and hashlib.sha256(src.read_bytes()).hexdigest()==SOURCE
v=Path('official/tools/target/release/vis').resolve()
a.out.mkdir(parents=True,exist_ok=False)
rows=[]
for dirpath in a.cohorts:
 d=dirpath.resolve();batch=list(csv.DictReader((d/'meta.csv').open()))
 for r in batch:r['input_sha']=r['sha256']
 work=(a.out/d.name).resolve();work.mkdir()
 job(6,d/'in',work,exe,v,batch)
 rows.extend(list(csv.DictReader((work/'worker-6/results.csv').open())))
assert len(rows)==9
z=dict(cases=len(rows),all_within_tl=all(r['status']=='ok' for r in rows),
       max_wall_s=max(float(r['wall']) for r in rows),max_cpu_s=max(float(r['cpu']) for r in rows),
       max_draw_us=max(int(r['draw_us']) for r in rows),
       max_child_rss_kiB=resource.getrusage(resource.RUSAGE_CHILDREN).ru_maxrss)
(a.out/'probe.json').write_text(json.dumps(z,indent=2)+'\n')
print(json.dumps(z,indent=2));assert z['all_within_tl']
