from pathlib import Path
import csv,sys,json
sys.dont_write_bytecode=True
from bench import replay,sha
compact,raw=map(Path,sys.argv[1:])
for d in (compact,raw):
    z=set()
    for l in (d/'SHA256SUMS').read_text().splitlines():
        s,f=l.split('  ',1)
        assert f not in z
        assert sha((d/f).read_bytes())==s,f
        z.add(f)
    assert sum(q.is_file()for q in d.rglob('*'))==len(z)+1
seeds=set(map(int,(compact/'exclude.txt').read_text().split()))
N=q=0
for d in ('focus','natural'):
 for v in json.loads((compact/'manifests'/f'{d}.json').read_text()):
  name=v['file'];inp=(raw/'input'/d/f'{name}.txt').read_bytes()
  assert sha(inp)==v['input_sha256'] and v['seed'] not in seeds
  seeds.add(v['seed'])
  base=(raw/'trace'/d/f'{name}.base.out').read_bytes()
  trace=(raw/'trace'/d/f'{name}.trace.out').read_bytes()
  def norm(b):return b'\n'.join(t for t in b.splitlines() if not t.startswith(b'#'))
  assert norm(base)==norm(trace)
  assert replay(inp,base)==replay(inp,trace)
  N+=1
 rows=list(csv.DictReader((compact/'results'/f'{d}.csv').open()))
 assert all(int(x['proof_queries'])==0 for x in rows)
 for v in rows:
    stem=f"{v['file']}.{v['snapshot']}";mode=v['mode'];f=raw/'trace'/d/f'{stem}.{mode}.claims'
    b=f.read_bytes().splitlines()
    assert len(b)==int(v['certified'])+1
    k,m=map(int,b[0].split()[1:3])
    assert k==int(v['considered']) and m==int(v['certified'])
 q+=len(rows)
assert (N,q)==(60,540)
print('60 case pairs byte-identical; 540 passive mode snapshots and all archive SHA verified')
