from pathlib import Path
import csv,hashlib,shutil
r=Path.cwd()
p=r/'checkpoints/ahc056-branch-aware-replay'
raw=r/'checkpoints/ahc056-branch-aware-replay-raw'
assert not p.exists() and not raw.exists()
shutil.copytree('publication',p,ignore=shutil.ignore_patterns('__pycache__','*.pyc'))
for x in ('source','results','manifests'):(p/x).mkdir()
expected={'state-probe':40,'state-natural':140,'state-stress':80,
'road-smoke':16,'road-natural':112,'road-stress':64,
'fixed-cache':16,'fixed-parent':8,'fixed-state':40,
'refine-probe':40,'refine-natural':140,'refine-stress':80,'held-rep':120,'held-rep-stress':72}
f={a.parent.name:a for a in (r/'results').glob('*/scores.csv')}
assert set(f)==set(expected)
arms=set()
for g,n in expected.items():
 z=list(csv.DictReader(f[g].open()));assert len(z)==n,(g,len(z),n)
 if g=='fixed-state':arms.add('fixed')
 else:arms.update(x['arm']for x in z)
 shutil.copy2(f[g],p/'results'/f'{g}.csv')
 dst=raw/'output'/g;dst.mkdir(parents=True)
 for x in z:
  name=f"{x['file']}.{x['arm']}.out"
  shutil.copy2(f[g].parent/'raw'/name,dst/name)
for a in sorted(arms):
 shutil.copy2(r/'build'/f'{a}.cpp',p/'source'/f'{a}.cpp')
for h in sorted((r/'dev').glob('*/manifest.csv')):
 g=h.parent.name
 shutil.copy2(h,p/'manifests'/f'{g}.csv')
 shutil.copytree(h.parent/'in',raw/'input'/g)
for x in (r/'results').iterdir():
 if x.is_file():shutil.copy2(x,p/'results'/x.name)
for x in (p,raw):
 f=sorted(q for q in x.rglob('*')if q.is_file())
 (x/'SHA256SUMS').write_text(''.join(f'{hashlib.sha256(q.read_bytes()).hexdigest()}  {q.relative_to(x)}\n'for q in f))
 print(x.name,len(f)+1,max(q.stat().st_size for q in f))
