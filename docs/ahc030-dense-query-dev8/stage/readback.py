import argparse,csv,gzip,hashlib,re,tarfile
from pathlib import Path
from tapes import Judge
p=argparse.ArgumentParser();p.add_argument('root',type=Path);p.add_argument('input_root',type=Path)
a=p.parse_args()
ev=a.root/'evidence'
with gzip.open(ev/'score.tsv.gz','rt') as f:r=list(csv.DictReader(f,delimiter='\t'))
assert len(r)==32
with tarfile.open(ev/'outputs.tar.gz','r:gz') as t:
 for x in r:
  stem=f"{x['cohort']}.{x['case']}.{x['arm']}"
  out=t.extractfile(stem+'.out').read();err=t.extractfile(stem+'.err').read()
  data=(a.input_root/x['cohort']/'in'/f"{x['case']}.txt").read_bytes()
  j=Judge(data)
  for line in out.splitlines():j.play(line)
  assert j.solved and int(x['score'])==j.score() and re.fullmatch(rb'Score = '+str(j.score()).encode()+rb'\s*',err)
  act=b'\n'.join(v.strip() for v in out.splitlines() if v.strip() and not v.strip().startswith(b'#'))
  assert hashlib.sha256(act).hexdigest()==x['action_sha256']
  assert len(j.dig)==int(x['drill']) and float(x['wall'])<3.
print('readback_official_and_independent=32')
