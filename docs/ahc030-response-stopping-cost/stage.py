from pathlib import Path
import csv,hashlib,shutil
r=Path.cwd()
p=r/'checkpoints/ahc030-response-stopping-cost'
raw=r/'checkpoints/ahc030-response-stopping-cost-raw'
assert not p.exists()and not raw.exists()
shutil.copytree('publication',p,ignore=shutil.ignore_patterns('__pycache__','*.pyc'))
for x in ('source','results','manifests'):(p/x).mkdir()
counts={'probe':8,'few':24,'large':12,'natural':32,'rep-few':18,'rep-large':16,'rep-natural':24}
initial=['probe','few','large','natural']
expected={k:5*counts[k]for k in initial}
expected.update({f'join-{k}':5*v for k,v in counts.items()})
expected.update({f'tape-{k}':v for k,v in counts.items()if k.startswith('rep-')})
found={x.parent.name for x in (r/'results').glob('*/scores.csv')}
assert found==set(expected),(found,set(expected))
a=set()
for k,n in expected.items():
 d=r/'results'/k
 z=list(csv.DictReader((d/'scores.csv').open()))
 assert len(z)==n and all(x['solved']=='1' and float(x['seconds'])<3. for x in z),(k,len(z),n)
 a.update(x['arm'] for x in z)
 shutil.copy2(d/'scores.csv',p/'results'/f'{k}.csv')
 shutil.copytree(d/'raw',raw/'output'/k)
for v in sorted(a):
 shutil.copy2(r/'build'/f'{v}.cpp',p/'source'/f'{v}.cpp')
for k in counts:
 d=r/'dev'/k
 shutil.copy2(d/'meta.csv',p/'manifests'/f'{k}.csv')
 shutil.copytree(d/'in',raw/'input'/k)
for f in (r/'results').glob('*.txt'):
 if f.name not in ('late-initial-diagnostic.txt',):
  shutil.copy2(f,p/'results'/f.name)
for s in (p,raw):
 f=sorted(x for x in s.rglob('*') if x.is_file())
 (s/'SHA256SUMS').write_text(''.join(f'{hashlib.sha256(z.read_bytes()).hexdigest()}  {z.relative_to(s)}\n' for z in f))
 print(s.name,len(f)+1,max(z.stat().st_size for z in f))
