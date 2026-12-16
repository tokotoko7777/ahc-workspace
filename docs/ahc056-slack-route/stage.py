from pathlib import Path
import csv,hashlib,json,shutil
p=Path.cwd();out=p/'checkpoints/ahc056-slack-route';raw=p/'checkpoints/ahc056-slack-route-raw'
layout=json.loads((p/'publication/layout.json').read_text())
assert not out.exists() and not raw.exists()
shutil.copytree('publication',out,ignore=shutil.ignore_patterns('__pycache__','*.pyc'))
for x in ('source','results','manifests'):(out/x).mkdir()
files={'unit','priceunit'}
for g,(h,n) in layout.items():
 d=p/'results'/g
 rows=list(csv.DictReader((d/'scores.csv').open()));assert len(rows)==n
 if g=='fixed':files.add('fixed')
 elif g=='pair':files.add('pairunit')
 else:files.update(r['arm']for r in rows)
 shutil.copy2(d/'scores.csv',out/'results'/f'{g}.csv')
 if g=='pair':
  for f in d.glob('pair-*.txt'):shutil.copy2(f,out/'results'/f.name)
 z=raw/'output'/g;z.mkdir(parents=True)
 for x in rows:
  nm=f"{x['file']}.{x['arm']}.out";shutil.copy2(d/'raw'/nm,z/nm)
for x in sorted(files):shutil.copy2(p/'build'/f'{x}.cpp',out/'source'/f'{x}.cpp')
for h in sorted({h for h,n in layout.values()}):
 d=p/'dev'/h
 shutil.copy2(d/'manifest.csv',out/'manifests'/f'{h}.csv')
 shutil.copy2(d/'seed.txt',out/'manifests'/f'{h}-generated-seeds.txt')
 shutil.copytree(d/'in',raw/'input'/h)
for x in ('unit.txt','priceunit.txt','diagnostics.txt','pair-summary.txt','summary.json'):
 shutil.copy2(p/'results'/x,out/'results'/x)
for d in (out,raw):
 fs=sorted(q for q in d.rglob('*')if q.is_file())
 (d/'SHA256SUMS').write_text(''.join(f'{hashlib.sha256(f.read_bytes()).hexdigest()}  {f.relative_to(d)}\n' for f in fs))
 print(d.name,len(fs)+1,max(f.stat().st_size for f in fs))
