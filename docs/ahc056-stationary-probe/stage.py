from pathlib import Path
import csv,hashlib,json,shutil
p=Path.cwd();s=p/'checkpoints/ahc056-stationary-probe';r=p/'checkpoints/ahc056-stationary-probe-raw'
assert not s.exists()and not r.exists()
shutil.copytree('publication',s,ignore=shutil.ignore_patterns('__pycache__','*.pyc'))
for x in ('source','manifests','results'):(s/x).mkdir()
layout=json.loads((s/'layout.json').read_text())
arms={'unit','fixed'}
for g,(h,n)in layout.items():
 d=p/'results'/g;rows=list(csv.DictReader((d/'scores.csv').open()))
 assert len(rows)==n
 if g!='fixed':arms.update(x['arm']for x in rows)
 else:
  q=s/'results/fixed-detail';q.mkdir()
  for f in d.glob('*.txt'):shutil.copy2(f,q/f.name)
 shutil.copy2(d/'scores.csv',s/'results'/f'{g}.csv')
 z=r/'output'/g;z.mkdir(parents=True)
 for x in rows:
  name=f"{x['file']}.{x['arm']}.out";shutil.copy2(d/'raw'/name,z/name)
for x in sorted(arms):shutil.copy2(p/'build'/f'{x}.cpp',s/'source'/f'{x}.cpp')
for h in sorted({h for h,n in layout.values()}):
 d=p/'dev'/h
 shutil.copy2(d/'manifest.csv',s/'manifests'/f'{h}.csv');shutil.copy2(d/'seed.txt',s/'manifests'/f'{h}-generated-seeds.txt')
 shutil.copytree(d/'in',r/'input'/h)
for x in ('unit.txt','summary.json'):shutil.copy2(p/'results'/x,s/'results'/x)
for d in (s,r):
 fs=sorted(f for f in d.rglob('*')if f.is_file())
 (d/'SHA256SUMS').write_text(''.join(f'{hashlib.sha256(f.read_bytes()).hexdigest()}  {f.relative_to(d)}\n' for f in fs))
 print(d.name,len(fs)+1,max(f.stat().st_size for f in fs))
