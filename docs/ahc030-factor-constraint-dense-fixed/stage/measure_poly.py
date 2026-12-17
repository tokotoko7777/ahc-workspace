import argparse,csv,hashlib,subprocess
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument('outfile',type=Path)
p.add_argument('tapes',nargs='+',type=Path)
p.add_argument('--bound',type=int,default=50000)
p.add_argument('--cap',type=int,default=512)
p.add_argument('--work',type=int,default=300000)
p.add_argument('--binary',type=Path,default=Path('bin/audit-poly'))
a=p.parse_args()
with a.outfile.open('x') as f:
 print('cohort\tcase\tseed\tmode\tdrill\tcomponent\tfields\tconstraints\tedges\tdomains\tsignatures\tcycle_rank\tcut_equations\tpoly_dim\tremaining_cycles\tcanonical_target_sum\tpoly_complete\tmitm_complete\tstrong_mitm_if_rescue\treason\tpoly_work\tmitm_nodes\tcircuit_nodes\tconvs\tconvolution_pairs\tnonzero_roots\tretained_sites\tremoved_sites\tpoly_exact_support\tmitm_exact_support\tmodel_us\tpoly_us\tmitm_us',file=f,flush=True)
 for dir in a.tapes:
  for r in csv.DictReader((dir/'scores.tsv').open(),delimiter='\t'):
   name=r['case']+'.'+r['mode']
   public=(dir/(name+'.pub')).read_bytes()
   assert hashlib.sha256(public).hexdigest()==r['public_sha256']
   z=subprocess.run([a.binary,str(a.bound),str(a.work),str(a.cap)],input=public,check=True,capture_output=True,timeout=15)
   for line in z.stdout.decode().splitlines():
    print(dir.name,r['case'],r['seed'],r['mode'],line,sep='\t',file=f)
   f.flush()
