from pathlib import Path
import csv,hashlib,json,shutil
p=Path.cwd()
out=p/'checkpoints/ahc056-capacity-confirmation';raw=p/'checkpoints/ahc056-capacity-confirmation-raw'
layout=json.loads((p/'publication/layout.json').read_text())
assert not out.exists() and not raw.exists()
shutil.copytree('publication',out,ignore=shutil.ignore_patterns('__pycache__','*.pyc'))
shutil.copytree('source',out/'source')
for z in ('results','manifests'):(out/z).mkdir()
for g,(h,n)in layout.items():
 d=p/'results'/g
 table=list(csv.DictReader((d/'scores.csv').open()));assert len(table)==n
 shutil.copy2(d/'scores.csv',out/'results'/f'{g}.csv')
 shutil.copy2(p/'dev'/h/'manifest.csv',out/'manifests'/f'{h}.csv')
 shutil.copy2(p/'dev'/h/'seed.txt',out/'manifests'/f'{h}-generated-seeds.txt')
 shutil.copytree(p/'dev'/h/'in',raw/'input'/h)
 z=raw/'output'/g;z.mkdir(parents=True)
 for row in table:
  name=f"{row['file']}.{row['arm']}.out";shutil.copy2(d/'raw'/name,z/name)
for name in ('gate.json','diagnostics.txt'):
 shutil.copy2(p/'results'/name,out/'results'/name)
for d in (out,raw):
 fs=sorted(x for x in d.rglob('*')if x.is_file())
 (d/'SHA256SUMS').write_text(''.join(f'{hashlib.sha256(f.read_bytes()).hexdigest()}  {f.relative_to(d)}\n'for f in fs))
 print(d.name,len(fs)+1,max(f.stat().st_size for f in fs))
