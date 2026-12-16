#!/usr/bin/env python3
import argparse,csv,json
from pathlib import Path
from bench import replay,sha
p=argparse.ArgumentParser()
p.add_argument('compact',type=Path);p.add_argument('raw',type=Path);a=p.parse_args()
c,raw=a.compact,a.raw
for root in (c,raw):
 ls=(root/'SHA256SUMS').read_text().splitlines()
 paths=set()
 for l in ls:
  s,f=l.split('  ',1);q=root/f
  assert s==sha(q.read_bytes()) and f not in paths,(root,f)
  paths.add(f)
 assert len(paths)+1==sum(x.is_file() for x in root.rglob('*'))
exc=set(map(int,(c/'exclude.txt').read_text().split()))
ns=0
for f in sorted((c/'manifests').glob('*.json')):
 name=f.stem
 inputs=raw/'input'/name
 m=json.loads(f.read_text())
 assert f.read_bytes()==(inputs/'manifest.json').read_bytes()
 inp={}
 for z in m:
  assert z['seed'] not in exc;exc.add(z['seed'])
  inp[z['file']]=(inputs/'in'/f"{z['file']}.txt").read_bytes()
  assert sha(inp[z['file']])==z['input_sha256']
 print(name,len(inp),end=' ')
 seen=set()
 for v in csv.DictReader((c/'results'/f'{name}.csv').open()):
  k=(v['file'],v['arm'],v['rep'])
  assert k not in seen;seen.add(k)
  out=(raw/'output'/f'{name}_raw'/('.'.join(k)+'.out')).read_bytes()
  assert v['normal_sha']==sha(out)
  assert v['input_sha256']==sha(inp[k[0]]) and int(v['absolute'])==replay(inp[k[0]],out)['absolute']
 print('outputs',len(seen))
 assert len(seen)==len(list((raw/'output'/f'{name}_raw').glob('*.out')))
 ns+=len(seen)
for name,orig in {'threshold-focus':'focus0','threshold-natural':'natural0'}.items():
  inputs=raw/'input'/orig
  m=json.loads((inputs/'manifest.json').read_text())
  inp={z['file']:(inputs/'in'/f"{z['file']}.txt").read_bytes() for z in m}
  seen=set()
  for v in csv.DictReader((c/'results'/f'{name}.csv').open()):
   k=(v['file'],v['arm'],v['rep'])
   assert k not in seen;seen.add(k)
   out=(raw/'output'/f'{name}_raw'/('.'.join(k)+'.out')).read_bytes()
   assert sha(out)==v['normal_sha']
   assert v['input_sha256']==sha(inp[k[0]]) and int(v['absolute'])==replay(inp[k[0]],out)['absolute']
  assert len(seen)==len(list((raw/'output'/f'{name}_raw').glob('*.out')))
  ns+=len(seen)
  print(name,'outputs',len(seen))
print('exact integer + bytes',ns)
