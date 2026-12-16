#!/usr/bin/env python3
from pathlib import Path
import csv,hashlib,sys
sys.dont_write_bytecode=True
from bench import replay
p,raw=map(Path,sys.argv[1:])
def sha(x):return hashlib.sha256(x).hexdigest()
for root in (p,raw):
 use=set()
 for l in (root/'SHA256SUMS').read_text().splitlines():
    h,f=l.split('  ',1)
    assert f not in use and sha((root/f).read_bytes())==h
    use.add(f)
 assert len(use)+1==sum(v.is_file() for v in root.rglob('*'))
counts={'probe':8,'natural':28,'stress':16,'fixed':8,'rep':40,'rep-stress':24}
expected={'state-probe':40,'state-natural':140,'state-stress':80,
'road-smoke':16,'road-natural':112,'road-stress':64,
'fixed-cache':16,'fixed-parent':8,'fixed-state':40,
'refine-probe':40,'refine-natural':140,'refine-stress':80,'held-rep':120,'held-rep-stress':72}
which={'road-smoke':'probe','fixed-cache':'fixed','fixed-state':'fixed','fixed-parent':'fixed'}
by={};used=set()
for g,n in counts.items():
    z=list(csv.DictReader((p/'manifests'/f'{g}.csv').open()));assert len(z)==n
    by[g]={}
    for a in z:
        seed=a['seed'];assert seed not in used;used.add(seed)
        data=(raw/'input'/g/f"{a['file']}.txt").read_bytes()
        assert sha(data)==a['input_sha256']
        by[g][a['file']]=(a,data)
total=0
for g,n in sorted(expected.items()):
    z=list(csv.DictReader((p/'results'/f'{g}.csv').open()));assert len(z)==n
    src=which.get(g,g.split('-',1)[1])
    path=raw/'output'/g;seen=set()
    for a in z:
        ref,data=by[src][a['file']]
        assert all(a[k]==ref[k]for k in ('seed','input_sha256','X'))
        name=f"{a['file']}.{a['arm']}.out"
        assert name not in seen;seen.add(name)
        blob=(path/name).read_bytes();assert sha(blob)==a['output_sha256']
        n0,c,q,m,t,mh=replay(data,blob);assert t==int(a['X'])
        assert (n0,c,q,m,t,mh)==tuple(map(int,[a['score'],a['C'],a['Q'],a['M'],a['steps'],a['trace']]))
        move=replay(data,blob,True)
        text=str(move) if g=='fixed-state' else '\n'.join(','.join(map(str,v))for v in move)
        assert a['move_sha256']==sha(text.encode())
        if g!='fixed-state':assert float(a['seconds'])<2.
        total+=1
    assert len(list(path.glob('*.out')))==n
    print(g,n,'official recorded and independent exact')
assert len(used)==124 and total==968
print('total',len(used),total)
