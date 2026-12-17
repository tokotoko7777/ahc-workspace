"""Correctness-only; no elapsed-time comparison."""
from pathlib import Path
from run import check,sha
import subprocess,csv,gzip
p=Path('dev/unit-control')
fields=('file','arm','score','Q','input_sha256','output_sha','answer_sha')
spec=list(csv.DictReader((p/'manifest.csv').open()));assert len(spec)==8
out=Path('fixed-raw');out.mkdir()
with Path('checks/fixed.csv').open('x')as f:
 w=csv.DictWriter(f,fieldnames=fields);w.writeheader()
 for x in spec:
  data=(p/(x['file']+'.txt')).read_bytes();assert sha(data)==x['input_sha256']
  primary=None
  for arm in ('base','pair','risk','speed'):
   y=subprocess.run(['tools/target/release/tester','build/'+arm],input=data,stdout=subprocess.PIPE,stderr=subprocess.PIPE,timeout=3.,check=True)
   z=check(data,y.stdout,y.stderr)
   for ext,b in [('txt',y.stdout),('log',y.stderr)]:
    (out/(x['file']+'-'+arm+'.'+ext+'.gz')).write_bytes(gzip.compress(b,mtime=0))
   row=x|z|{'arm':arm}
   w.writerow({k:row[k]for k in fields});f.flush()
   if primary is None:primary=y.stdout
   assert primary==y.stdout,(x['file'],arm)
print('PASS: fixed input 8, exact official dialogues 32')
