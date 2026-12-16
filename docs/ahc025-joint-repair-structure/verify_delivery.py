#!/usr/bin/env python3
"""Verify all archived case input and solver dialogue bytes against saved ledgers."""
from pathlib import Path
import argparse,csv,hashlib,json
p=argparse.ArgumentParser()
p.add_argument('compact',type=Path);p.add_argument('raw',type=Path)
p.add_argument('--original-seeds',type=Path)
a=p.parse_args()
sha=lambda f:hashlib.sha256(f.read_bytes()).hexdigest()
def seal(q):
 files=set()
 for row in (q/'SHA256SUMS').read_text().splitlines():
  digest,n=row.split('  ',1)
  assert n not in files and sha(q/n)==digest,(q,n)
  files.add(n)
 assert files=={f.relative_to(q).as_posix()for f in q.rglob('*')if f.is_file() and f!=q/'SHA256SUMS'}
 return len(files)
def ledger(s):
 for k in [s,'speed-held-'+s,'proof-held-'+s,'score-held-'+s]:
  p=a.compact/'results'/(k+'.csv')
  if p.exists():return [p]
  q=sorted((a.compact/'results').glob(k+'-[0-9][0-9].csv'))
  if q:return q
 raise Exception(s)
def group(n):
 same={'spread-check':'smoke','kick-check':'smoke','trace-check':'smoke','robust-check':'smoke',
       'rank-shadow':'smoke','rank-fixed':'repair-focus','query-fixed':'regime',
       'half-extra':'natural4','d2-late':'d2-focus','mixed-proof':'smoke','proof-index-fixed':'repair-focus','proof-index-shadow':'smoke'}
 return same.get(n,n)
body=seal(a.compact)+seal(a.raw)
used={};hashes=set();inp={}
for f in sorted((a.raw/'input').glob('*/manifest.json')):
 n=f.parent.name
 x=json.loads(f.read_text())
 assert sha(f)==sha(a.compact/'manifests'/(n+'.json'))
 inp[n]={}
 for z in x:
  assert z['seed'] not in used and z['input_sha256'] not in hashes,(n,z)
  used[z['seed']]=n;hashes.add(z['input_sha256'])
  assert sha(f.parent/'in'/(z['file']+'.txt'))==z['input_sha256']
  inp[n][z['file']]=z
past=set(map(int,(a.compact/'exclude_prior.txt').read_text().split()))
assert not past.intersection(used)
if a.original_seeds:
 assert sha(a.original_seeds)=='8a39261299bef0387172c0e0c4523c49b0cb993efd4f702ec7cf5124cf5b4c55'
 assert not set(map(int,a.original_seeds.read_text().split())).intersection(used)
x={}
for d in sorted((a.raw/'output').glob('*-raw')):
 n=d.name[:-4];expected=set();z=inp[group(n)]
 for f in ledger(n):
  for row in csv.DictReader(f.open()):
   assert row['seed']==str(z[row['file']]['seed']) and row['input_sha256']==z[row['file']]['input_sha256']
   v=f"{row['file']}.{row['arm']}.{row['rep']}.out"
   assert v not in expected and sha(d/v)==row['normal_sha']
   expected.add(v)
 assert expected=={f.name for f in d.iterdir()}
 x[n]=len(expected)
print(json.dumps(dict(files=body+2,distinct_inputs=len(used),recorded_dialogues=sum(x.values()),suites=x),indent=2))
