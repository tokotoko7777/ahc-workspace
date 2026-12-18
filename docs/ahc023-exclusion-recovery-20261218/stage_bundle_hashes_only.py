from hashlib import sha256
from zipfile import ZipFile
import csv,gzip,io,json,re
from pathlib import Path
r=Path.cwd()
stage=r/'stage/ahc023-exclusion-recovery-20261218'
zip_path=r/'run/native/official.zip'
sha=lambda b:sha256(b).hexdigest()
ZIP='0934a5019b97236d97907347f3910feb4fe4bd7c77bf016c76b9f251da08f7e7'
assert sha(zip_path.read_bytes())==ZIP
with ZipFile(zip_path) as z:
    m=z.read('tools/seeds.txt')
    declared=list(map(int,m.split()))
    assert sha(m)=='6d506216aa5bad159f167e2535293b4e5ec8e1073b64449d30b66b460ebf6da0'
    assert declared==list(range(100))
    assert z.read('tools/README.md').decode().find('contains pre-generated input files for seed=0-99')>=0
    files={x for x in z.namelist() if re.fullmatch(r'tools/in/\d{4}\.txt',x)}
    assert len(files)==100
    bundles=[]
    for s in declared:
        name=f'tools/in/{s:04}.txt'
        assert name in files
        x=z.read(name)
        bundles.append(dict(seed=s,member=name,raw_sha256=sha(x),whitespace_normalized_sha256=sha(b' '.join(x.split())+b'\n')))
with (stage/'official-bundled-exclusion.csv').open('x',newline='') as f:
    q=csv.DictWriter(f,list(bundles[0]),lineterminator='\n')
    q.writeheader();q.writerows(bundles)
p=stage/'parts'
def combine(kind):
    return b''.join(x.read_bytes() for x in sorted(p.glob(kind+'-part.*')))
def gz(n,data):
    (stage/n).write_bytes(gzip.compress(data,compresslevel=9,mtime=0))
num=combine('numeric');old=set(num.split())
assert len(old)==4876 and len(num.split())==4876
assert all(str(s).encode() not in old for s in declared)
gz('known-numeric-4876.txt.gz',num)
gz('conservative-numeric-4976.txt.gz',b''.join(x+b'\n' for x in sorted(old|{str(v).encode() for v in declared},key=int)))
prev=combine('original')
assert prev.count(b'\n')==3962
gz('raw-original-proofs-3962.csv.gz',b'seed,raw_sha256,source_index\n'+prev)
gz('deterministic-existing-hashes.csv.gz',(r/'pub/issued-hash-only/raw-hashes.csv').read_bytes())
print('100 ZIP-bundled cases hashes only; no solver/gen/scoring')
