import argparse,csv,gzip,hashlib,tarfile
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument('root',type=Path)
p.add_argument('--record',type=Path)
a=p.parse_args()
groups={'fixed-all':48,'alias-pilot':48,'pulse-pilot':24,'anchor-pilot':32,'resize-pilot':32}
with tarfile.open(a.root/'evidence/raw-outputs.tar.gz','r:gz') as tar:
    for name,num in groups.items():
        with gzip.open(a.root/f'evidence/{name}.tsv.gz','rt') as f:rows=list(csv.DictReader(f,delimiter='\t'))
        assert len(rows)==num,(name,len(rows))
        keys=['case','seed','arm','C','Q','C+Q','rules','steps','path_sha256','judge','stdout_sha256']
        for item in rows:
            assert int(item['judge'])==int(item['C+Q'])==int(item['C'])+int(item['Q'])
            path=f"{name}/{item['case']}.{item['arm']}.out"
            with tar.extractfile(path) as f:
                assert hashlib.sha256(f.read()).hexdigest()==item['stdout_sha256']
        if a.record:
            with (a.record/name/'result.tsv').open() as f:replay=list(csv.DictReader(f,delimiter='\t'))
            assert [[r[k] for k in keys] for r in rows]==[[r[k] for k in keys] for r in replay],name
print(f'groups={len(groups)} verified_outputs={sum(groups.values())}')
