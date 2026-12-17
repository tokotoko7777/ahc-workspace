import argparse,csv,hashlib,subprocess
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument('outfile',type=Path)
p.add_argument('tapes',nargs='+',type=Path)
p.add_argument('--bound',type=int,default=50000)
p.add_argument('--cap',type=int,default=4096)
p.add_argument('--work',type=int,default=650000)
p.add_argument('--binary',type=Path,default=Path('bin/audit-dense'))
a=p.parse_args()
with a.outfile.open('x') as f:
 print('cohort\tcase\tseed\tmode\tdrill\tcomponent\tfields\tconstraints\tgraph_hash\tdense_dim\tmax_live\treason\tdense_complete\tpoly_complete\tmitm_complete\tdense_work\tproposals\tvalid_edges\tpoly_work\tmitm_nodes\tremoved_sites\tplain_pick\tweighted_pick\tverified\tmodel_us\tdense_us\tpoly_us\tmitm_us',file=f,flush=True)
 for dir in a.tapes:
  for r in csv.DictReader((dir/'scores.tsv').open(),delimiter='\t'):
   name=r['case']+'.'+r['mode']
   public=(dir/(name+'.pub')).read_bytes()
   assert hashlib.sha256(public).hexdigest()==r['public_sha256']
   z=subprocess.run([a.binary,str(a.bound),str(a.work),str(a.cap)],input=public,check=True,capture_output=True,timeout=15)
   for line in z.stdout.decode().splitlines():
    print(dir.name,r['case'],r['seed'],r['mode'],line,sep='\t',file=f)
   f.flush()
