import argparse,csv,hashlib,subprocess
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument('output',type=Path);p.add_argument('tapes',nargs='+',type=Path)
p.add_argument('--bound',type=int,default=30000)
a=p.parse_args()
with a.output.open('x') as f:
 print('cohort\tcase\tseed\tmode\tdrill\tcomponent\tfields\tconstraints\tdim\tknown\treason\told_complete\tpred_nodes\told_nodes\twork\tmodel_us\tpred_us\told_us',file=f)
 for d in a.tapes:
  for z in csv.DictReader((d/'scores.tsv').open(),delimiter='\t'):
   raw=(d/f"{z['case']}.{z['mode']}.pub").read_bytes()
   assert hashlib.sha256(raw).hexdigest()==z['public_sha256']
   eq=subprocess.run(['bin/predict-audit',str(a.bound)],input=raw,capture_output=True,check=True,timeout=10)
   for line in eq.stdout.decode().splitlines():print(d.name,z['case'],z['seed'],z['mode'],line,sep='\t',file=f)
   f.flush()
