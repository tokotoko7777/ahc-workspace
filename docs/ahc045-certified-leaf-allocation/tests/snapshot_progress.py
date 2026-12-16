"""Copy only complete formally validated CSV records while the shards run."""
import csv,hashlib,shutil,sys,tarfile
from pathlib import Path
p=Path(__file__).resolve().parent.parent
dest=Path(sys.argv[1]).resolve();dest.mkdir(parents=True,exist_ok=True)
prior=dest/'rows';prior.mkdir(exist_ok=True)
n=0
for f in sorted((p/'authentic/rows').glob('formal-*.csv')):
    raw=f.read_bytes();raw=raw[:raw.rfind(b'\n')+1]
    rows=list(csv.DictReader(raw.decode().splitlines()))
    assert all(int(r['score'])>0 and r['exact_small']==r['eligible_small'] for r in rows)
    n+=len(rows)
    (prior/f.name).write_bytes(raw)
for s in ['authentic/FROZEN.txt','authentic/meta.csv','checkpoints/FREEZE.md',
          'checkpoints/TERMINAL.sha256','checkpoints/HELD_BIN.sha256','checkpoints/GATE.PASSED']:
    shutil.copy2(p/s,dest/Path(s).name)
(dest/'COUNT.txt').write_text(f'validated_rows={n}\nexpected_total=3000\n')
rows=[]
for f in sorted(dest.rglob('*')):
    if f.is_file() and f.name!='FILES.sha256':rows.append(f'{hashlib.sha256(f.read_bytes()).hexdigest()}  {f.relative_to(dest)}')
(dest/'FILES.sha256').write_text('\n'.join(rows)+'\n')
out=dest.parent/(dest.name+'.tar.gz')
with tarfile.open(out,'w:gz') as t:t.add(dest,arcname=dest.name)
print(n,out,hashlib.sha256(out.read_bytes()).hexdigest())
