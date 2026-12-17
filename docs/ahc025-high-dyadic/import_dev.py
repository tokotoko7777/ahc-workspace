"""Bind the high-Q developer ledgers to the actual files and binaries."""
import json,hashlib,csv,sys,shutil,gzip
from pathlib import Path
from evidence import *
prior=Path('../extra-research/high')
Mapping={'debut':'develop','scale':'scale','lattice':'lattice','fast':'fast','mix':'mix','controls':'control'}
tags=['debut','scale','lattice','mix','controls']
for panel,sets in [('A',tags),('B',['debut','fast','mix','controls'])]:
 old=prior/panel;target=Path('dev',panel);target.mkdir(exist_ok=True)
 m=list(csv.DictReader((old/'manifest.csv').open()))
 for x in (old/'manifest.csv',old/'all_seeds.txt',*(old/(r['file']+'.txt')for r in m)):shutil.copyfile(x,target/x.name)
 for r in m:
  assert sha((target/(r['file']+'.txt')).read_bytes())==r['input_sha256'] and eligible(r)
 record={}
 for tag in sets:
  root=old/tag
  if not(root/'results.json').exists():
   if '--partial'in sys.argv:continue
   raise RuntimeError(f'incomplete: {root}')
  h=json.loads((root/'run.json').read_bytes())
  src=prior/(Mapping[tag]+'.cpp')
  assert sha(src.read_bytes())==h['source_sha256']
  assert sha((target/'manifest.csv').read_bytes())==h['manifest_sha256']
  assert sha(Path('build/base').read_bytes())==h['solver']
  t=list(csv.DictReader((root/'measure.csv').open()))
  n=len(h['arms']);assert len(t)==n*len(m)
  for i,r in enumerate(t):
   u,v=divmod(i,n)
   assert all(r[k]==w for k,w in m[u].items())
   assert r['arm']==h['arms'][(u+v)%n]and int(r['order'])==v
   assert float(r['wall'])<1.85
   assert int(r['score'])>0
   if r['arm']=='solver':
    if r['file']in record:assert r['output_sha']==record[r['file']]
    record[r['file']]=r['output_sha']
   if '--deep'in sys.argv:
    inp=(target/(r['file']+'.txt')).read_bytes()
    def load(s):return gzip.decompress((root/r['arm']/(r['file']+'.'+s+'.gz')).read_bytes())
    ok=check(inp,load('txt'),load('log'))
    assert all(r[k]==str(w)for k,w in ok.items())
  for f,new in [('measure.csv','csv'),('results.json','json'),('run.json','run.json')]:
   shutil.copyfile(root/f,Path('results',panel+'-'+tag+'.'+new))
  print('import',panel,tag,len(t),flush=True)
