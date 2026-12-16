from pathlib import Path
import argparse,csv,hashlib,json,subprocess,sys,tempfile
sys.dont_write_bytecode=True
from bench import replay
arg=argparse.ArgumentParser()
arg.add_argument('source',type=Path);arg.add_argument('raw',type=Path)
arg.add_argument('--official',type=Path);args=arg.parse_args()
p,raw=args.source.resolve(),args.raw.resolve()
work=tempfile.TemporaryDirectory() if args.official else None
vis=args.official.resolve() if args.official else None
sha=lambda x:hashlib.sha256(x).hexdigest()
for d in (p,raw):
 names=set()
 for ln in (d/'SHA256SUMS').read_text().splitlines():
     h,n=ln.split('  ',1);assert n not in names
     names.add(n);assert sha((d/n).read_bytes())==h,n
 assert len(names)+1==sum(q.is_file()for q in d.rglob('*'))
expected=json.loads((p/'layout.json').read_text())
groups={'probe':12,'fixed':8,'refine':24}
groups={g:groups[g] for g,n in expected.values()}
inputs={};ids=set();allseeds=set()
for g,n in groups.items():
 rows=list(csv.DictReader((p/'manifests'/f'{g}.csv').open()));assert len(rows)==n
 seeds=set((p/'manifests'/f'{g}-generated-seeds.txt').read_text().split())
 assert not allseeds&seeds
 allseeds|=seeds;inputs[g]={}
 for x in rows:
    k=x['file'];assert k not in inputs[g] and x['seed'] not in ids and x['seed'] in seeds
    ids.add(x['seed'])
    z=(raw/'input'/g/f'{k}.txt').read_bytes();assert sha(z)==x['input_sha256']
    inputs[g][k]=(x,z)
assert sha((p/'source/base.cpp').read_bytes())=='f3338c6933bbda16e733eb057de56665a964bf3803e3d7fb48d01308b1ffa26d'
total=0;wall=[]
for run,(g,n) in expected.items():
 rows=list(csv.DictReader((p/'results'/f'{run}.csv').open()));assert len(rows)==n
 out=raw/'output'/run
 seen=set()
 for x in rows:
    k=x['file'],x['arm'];assert k not in seen
    seen.add(k)
    old,data=inputs[g][x['file']]
    assert all(old[k]==x[k] for k in ('seed','input_sha256','X'))
    q=out/f"{x['file']}.{x['arm']}.out"
    trace=q.read_bytes();assert sha(trace)==x['output_sha256']
    if vis:
      inp=raw/'input'/g/f"{x['file']}.txt"
      z=subprocess.run([vis,inp,q],cwd=work.name,capture_output=True,timeout=8,check=True)
      assert z.stdout.strip()==f"Score = {x['score']}".encode()
    assert replay(data,trace)==tuple(map(int,[x[k]for k in ['score','C','Q','M','steps','trace']]))
    assert int(x['X'])<=int(x['steps'])<=int(x['T'])
    if x['arm'] in ('base','more','shadow','fixed4','fixed5','shadowS'):
        assert int(x['steps'])==int(x['X'])
    path=replay(data,trace,True)
    assert int(x['steps'])-int(x['X'])==sum(a==4 for y,z,a in path)
    assert sha('\n'.join(','.join(map(str,v))for v in path).encode())==x['move_sha256']
    if run not in ('fixed','pair'):
      assert float(x['seconds'])<2.
      wall.append((float(x['seconds']),run,x['file'],x['arm']))
    total+=1
 print(run,n)
assert len(ids)==sum(groups.values()) and total==sum(n for g,n in expected.values())
print(len(ids),'fresh distinct generated inputs;',total,'exact/legal outcomes; max timed wall',max(wall))
