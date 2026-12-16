#!/usr/bin/env python3
from pathlib import Path
import csv,sys,hashlib
sys.dont_write_bytecode=True
from benchmark import replay
sha=lambda x:hashlib.sha256(x).hexdigest()
p,raw=map(Path,sys.argv[1:])
for root in (p,raw):
 seen=set()
 for l in (root/'SHA256SUMS').read_text().splitlines():
  s,f=l.split('  ',1)
  assert f not in seen;seen.add(f)
  assert s==sha((root/f).read_bytes())
 assert len(seen)+1==sum(x.is_file() for x in root.rglob('*'))
uni=set();d={}
for m in sorted((p/'manifests').glob('*.csv')):
 meta={}
 for z in csv.DictReader(m.open()):
  assert int(z['seed']) not in uni;uni.add(int(z['seed']))
  src=(raw/'input'/m.stem/f"{z['file']}.txt").read_bytes()
  assert sha(src)==z['input_sha256']
  meta[z['file']]=(z,src)
 d[m.stem]=meta
count=0
expected={'medium':112,'large':200,'natural':360,'rep-large':160,'rep-natural':200,'reprobe':28}
assert len(uni)==112
assert {f.name for f in (raw/'output').iterdir()}==set(expected)
for k,r in sorted((h.name,h)for h in (raw/'output').glob('*')):
 subtype='probe' if k=='reprobe' else k
 meta=d[subtype]
 rows=list(csv.DictReader((p/'results'/f'{k}.csv').open()))
 assert len(rows)==expected[k]
 paths=set()
 for z in rows:
  name=f"{z['file']}.{z['arm']}.{z['rep']}.out"
  assert name not in paths;paths.add(name)
  zz,src=meta[z['file']]
  assert z['seed']==zz['seed'] and z['input_sha256']==zz['input_sha256']
  actions=(r/name).read_bytes()
  j=replay(src,actions).result()
  for f in ('score','solved','ops','drills','surveys','guesses','wrong'):
   assert int(j[f])==int(z[f]),(k,name,f)
  assert j['action_sha256']==z['action_sha256']
  assert float(z['seconds'])<3.
  count+=1
 assert len(paths)==sum(q.is_file()for q in r.glob('*.out'))
 print(k,len(rows),'exact')
assert count==sum(expected.values())
print(len(uni),'distinct dev inputs',count,'official and independent outcomes')
