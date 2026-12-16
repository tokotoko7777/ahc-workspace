#!/usr/bin/env python3
"""Additional development-only fixture, selected by visible topology."""
import hashlib,json,subprocess,sys
from pathlib import Path
from replay import parse
gen,orig,root=map(lambda x:Path(x).resolve(),sys.argv[1:4])
sys.setrecursionlimit(2500)
stage=root/'aisledev';stage.mkdir(exist_ok=True,parents=True)
taken={int(x) for x in orig.read_text().split()}
for f in (Path(__file__).resolve().parent/'excluded').glob('*.txt'):
    taken.update(int(s) for s in f.read_text().split() if s.isdigit())
for p in root.glob('*/manifest.json'):
    if p.parent!=stage:taken.update(int(row['seed']) for row in json.loads(p.read_text()))
def islands(graph,root):
    q=[];mark=[-1]*len(graph);low=mark.copy();gates=set()
    def visit(v,par):
        low[v]=mark[v]=len(q);q.append(v)
        for w in graph[v]:
            if w==par:continue
            if mark[w]>=0:low[v]=min(low[v],mark[w]);continue
            visit(w,v)
            low[v]=min(low[v],low[w])
            if low[w]>=mark[v] and v!=root and 2<=len(q)-mark[w]<=35:gates.add(v)
    visit(root,-1)
    return len(gates)
seeds=[]
for j in range(120):
    raw=hashlib.sha256(f'20261216/ahc023/aisle-confirm/2/{j}'.encode()).digest()
    x=int.from_bytes(raw[:8],"big")
    assert x not in taken; taken.add(x);seeds.append(x)
file=stage/'seeds.txt';file.write_text(''.join(str(x)+'\n' for x in seeds))
if not (stage/'in').exists():subprocess.run([gen,file],cwd=stage,check=True,capture_output=True)
out=[]
for j,key in enumerate(seeds):
    f=f'{j:04}';raw=(stage/'in'/f'{f}.txt').read_bytes()
    t,h,w,root,g,crops=parse(raw);count=islands(g,root)
    if count<1:continue
    out.append(dict(file=f,seed=key,d=key%4+1,supply=sum(e-s+1 for s,e in crops),input_sha=hashlib.sha256(raw).hexdigest(),island_gates=count))
    if len(out)==14:break
assert len(out)==14
(stage/'manifest.json').write_text(json.dumps(out,indent=2)+'\n')
