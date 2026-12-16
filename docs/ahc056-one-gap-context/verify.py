#!/usr/bin/env python3
from pathlib import Path
import csv,hashlib,sys
sys.dont_write_bytecode=True
from bench import replay
p,raw=map(Path,sys.argv[1:])
sha=lambda d:hashlib.sha256(d).hexdigest()
for d in (p,raw):
 names=set()
 for ln in (d/'SHA256SUMS').read_text().splitlines():
    h,n=ln.split('  ',1);assert n not in names
    names.add(n);assert sha((d/n).read_bytes())==h,n
 assert len(names)+1==sum(q.is_file()for q in d.rglob('*'))
expected={'fixed':24,'fixed-rematch':40,'gap-probe':40,'gap-natural':140,'gap-stress':80,
          'refine-probe':48,'refine-natural':168,'refine-stress':96,'constrained-natural':112,'constrained-stress':64}
groups={'probe':8,'natural':28,'stress':16,'fixed':8};inputs={};ids=set()
for g,n in groups.items():
 rows=list(csv.DictReader((p/'manifests'/f'{g}.csv').open()));assert len(rows)==n
 inputs[g]={}
 for x in rows:
    k=x['file'];assert k not in inputs[g]and x['seed']not in ids;ids.add(x['seed'])
    z=(raw/'input'/g/f'{k}.txt').read_bytes();assert sha(z)==x['input_sha256']
    inputs[g][k]=(x,z)
total=0
for g,n in expected.items():
 y='fixed' if g.startswith('fixed')else g.split('-',1)[1]
 rows=list(csv.DictReader((p/'results'/f'{g}.csv').open()));assert len(rows)==n
 out=raw/'output'/g
 for x in rows:
    old,data=inputs[y][x['file']]
    assert all(old[k]==x[k]for k in ('seed','input_sha256','X'))
    trace=(out/f"{x['file']}.{x['arm']}.out").read_bytes();assert sha(trace)==x['output_sha256']
    assert replay(data,trace)==tuple(map(int,[x[k]for k in ['score','C','Q','M','steps','trace']]))
    assert int(x['steps'])==int(x['X'])
    path=replay(data,trace,True)
    assert sha('\n'.join(','.join(map(str,v))for v in path).encode())==x['move_sha256']
    if not g.startswith('fixed'):assert float(x['seconds'])<2.
    total+=1
 print(g,n)
assert len(ids)==60 and total==812
print(len(ids),'new generated inputs;',total,'legal/exact outcomes')
