import csv,gzip,hashlib,re,sys,tarfile
from pathlib import Path
root=Path(sys.argv[1])
with gzip.open(root/'evidence/result.tsv.gz','rt') as f:ref=list(csv.DictReader(f,delimiter='\t'))
assert len(ref)==72
keep=[k for k in ref[0] if k!='wall_s']
with tarfile.open(root/'evidence/raw.tar.gz','r:gz') as a:
    for x in ref:
        z=a.extractfile(f"{x['case']}.{x['arm']}.out").read()
        assert hashlib.sha256(z).hexdigest()==x['stdout_sha256']
        assert int(x['judge'])==int(x['C'])+int(x['Q']) and x['judge']==x['C+Q']
if len(sys.argv)>2:
    with Path(sys.argv[2]).open() as f:check=list(csv.DictReader(f,delimiter='\t'))
    assert [[r[k] for k in keep] for r in ref]==[[r[k] for k in keep] for r in check]
print('verified=72')
