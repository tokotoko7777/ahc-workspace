import csv,gzip,hashlib,sys,tarfile
from pathlib import Path
root=Path(sys.argv[1]); rerun=Path(sys.argv[2]) if len(sys.argv)>2 else None
ev=root/'evidence'
with tarfile.open(ev/'tapes.tar.gz','r:gz') as t:
 for group,n in [('factor-natural',24),('factor-high12',12),('factor-high18',12),('shape-small2',4),('shape-small3',4)]:
  p='tape-'+group
  r=list(csv.DictReader(t.extractfile(p+'/scores.tsv').read().decode().splitlines(),delimiter='\t'))
  assert len(r)==n
  if rerun:
   assert r==list(csv.DictReader((rerun/p/'scores.tsv').open(),delimiter='\t'))
  for x in r:
   file=f"{p}/{x['case']}.{x['mode']}"
   for suf,k in [('.pub','public_sha256'),('.out','stdout_sha256')]:
    assert hashlib.sha256(t.extractfile(file+suf).read()).hexdigest()==x[k]
if rerun is not None:
 for p,n in [('factor-audit',533),('constraint-audit',533),('dense-audit',533),('independent-rescues',29),('query-value',27),('policy-control',29)]:
  if p.endswith('audit'):
   with gzip.open(ev/(p+'.tsv.gz'),'rt') as f:ref=list(csv.DictReader(f,delimiter='\t'))
  else:ref=list(csv.DictReader((ev/(p+'.tsv')).open(),delimiter='\t'))
  with (rerun/(p+'.tsv')).open() as f:new=list(csv.DictReader(f,delimiter='\t'))
  key=[k for k in ref[0] if not (k.endswith('_us') or k=='seconds')]
  assert len(ref)==n and len(new)==n and [[x[k] for k in key]for x in ref]==[[x[k] for k in key]for x in new],p
 for p in ['query-details/summary.tsv','query-details/by-reply.jsonl','small-support/results.tsv','small-support/by-response.jsonl']:
  assert (ev/p).read_bytes()==(rerun/p).read_bytes(),p
print('official_and_independent_tapes=56, fixed_component_snapshots=533, independent_rescues=29')
