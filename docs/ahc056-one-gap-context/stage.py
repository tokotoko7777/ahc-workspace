from pathlib import Path
import csv,hashlib,shutil
r=Path.cwd();out=r/'checkpoints/ahc056-one-gap-context';raw=r/'checkpoints/ahc056-one-gap-context-raw'
expected={'fixed':24,'fixed-rematch':40,'gap-probe':40,'gap-natural':140,'gap-stress':80,
          'refine-probe':48,'refine-natural':168,'refine-stress':96,'constrained-natural':112,'constrained-stress':64}
assert not out.exists()and not raw.exists()
shutil.copytree('publication',out,ignore=shutil.ignore_patterns('__pycache__','*.pyc'))
for z in ['source','results','manifests']:(out/z).mkdir()
a=set()
for g,n in sorted(expected.items()):
 d=r/'results'/g
 got=list(csv.DictReader((d/'scores.csv').open()));assert len(got)==n,(g,len(got),n)
 if g.startswith('fixed'):a.add('fixed2'if g=='fixed-rematch'else'fixed')
 else:a.update(z['arm']for z in got)
 shutil.copy2(d/'scores.csv',out/'results'/f'{g}.csv')
 p=raw/'output'/g;p.mkdir(parents=True)
 for z in got:
  name=f"{z['file']}.{z['arm']}.out";shutil.copy2(d/'raw'/name,p/name)
for name in sorted(a|{'joinUnit'}):
 shutil.copy2(r/'build'/f'{name}.cpp',out/'source'/f'{name}.cpp')
for g in ['probe','natural','stress','fixed']:
 d=r/'dev'/g
 shutil.copy2(d/'manifest.csv',out/'manifests'/f'{g}.csv')
 shutil.copytree(d/'in',raw/'input'/g)
for x in (r/'results').glob('*.txt'):
 shutil.copy2(x,out/'results'/x.name)
for d in (out,raw):
 f=sorted(z for z in d.rglob('*')if z.is_file())
 (d/'SHA256SUMS').write_text(''.join(f'{hashlib.sha256(q.read_bytes()).hexdigest()}  {q.relative_to(d)}\n'for q in f))
 print(d.name,len(f)+1,max(q.stat().st_size for q in f))
