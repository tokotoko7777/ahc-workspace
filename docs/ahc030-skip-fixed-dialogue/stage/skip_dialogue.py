import argparse,csv,hashlib,subprocess
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('output',type=Path);p.add_argument('tapes',nargs='+',type=Path)
a=p.parse_args()
with a.output.open('x') as f:
 print('cohort\tcase\tseed\tmode\treplay_style\tmatched_decisions\tconsumed_public_digs\tmatched_answers\tunknown_cell\tproof_calls\tcache_hits\tproven_omissions\tunused_nodes\told_cpu_us\tproof_cpu_us',file=f)
 for d in a.tapes:
  for r in csv.DictReader((d/'scores.tsv').open(),delimiter='\t'):
   pub=(d/f"{r['case']}.{r['mode']}.pub").read_bytes()
   assert hashlib.sha256(pub).hexdigest()==r['public_sha256']
   z=subprocess.run(['bin/skip-dialogue'],input=pub,capture_output=True,check=True,timeout=20)
   assert len(z.stdout.splitlines())==2
   for line in z.stdout.decode().splitlines():print(d.name,r['case'],r['seed'],r['mode'],line,sep='\t',file=f)
   f.flush()
