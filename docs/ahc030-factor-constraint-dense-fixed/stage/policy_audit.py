import argparse,csv,subprocess
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument('audit',type=Path);p.add_argument('output',type=Path)
p.add_argument('--exe',default='bin/policy-dump')
a=p.parse_args();see=set()
with a.output.open('x') as f:
 print('cohort\tcase\tseed\tmode\tdrill\tcomponent\tgraph_hash\tplain\tparent_uniform\tparent_weighted\tcomponent_uniform\tcomponent_weighted',file=f,flush=True)
 for r in csv.DictReader(a.audit.open(),delimiter='\t'):
  if r['dense_complete']!='1' or r['mitm_complete']!='0':continue
  k=(r['seed'],r['graph_hash'])
  if k in see:continue
  see.add(k)
  d=(a.audit.parent/r['cohort']/f"{r['case']}.{r['mode']}.pub").read_bytes()
  z=subprocess.run([a.exe,r['drill'],r['component']],input=d,capture_output=True,check=True,timeout=5)
  line=z.stdout.decode().strip()
  assert int(line.split()[-1])==int(r['weighted_pick'])
  print(*(r[x] for x in 'cohort case seed mode drill component graph_hash'.split()),line,sep='\t',file=f,flush=True)
