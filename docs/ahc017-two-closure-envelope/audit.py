#!/usr/bin/env python3
"""Read back chosen outputs, capacity, graph connectivity, integer scores, and hashes."""
import csv,hashlib,json,subprocess,sys,tempfile
from pathlib import Path
vis,ind,inputs,tables,logs=map(lambda x:Path(x).resolve(),sys.argv[1:6])
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
F=json.loads((inputs/'manifest.json').read_text())
manifest={r['file']:r for r in F};n=0
with tempfile.TemporaryDirectory() as temp:
    for f in sorted(tables.glob('*/cases.csv')):
        for r in csv.DictReader(f.open()):
            ident=manifest[r['file']]
            inp=inputs/'in'/(r['file']+'.txt')
            out=logs/f.parent.name/(r['file']+'-'+r['arm']+'.out')
            assert sha(inp)==r['sha256']==ident['sha256']
            assert sha(out)==r['out_sha']
            d,k,m,nv=[ident[x] for x in ('D','K','M','N')]
            assignment=list(map(int,out.read_text().split()))
            assert len(assignment)==m and all(1<=day<=d for day in assignment)
            for day in range(1,d+1):assert assignment.count(day)<=k
            arcs=[tuple(map(int,s.split()[:2])) for s in inp.read_text().splitlines()[1:1+m]]
            for day in range(1,d+1):
                parent=list(range(nv));reach=nv
                def root(v):
                    while parent[v]!=v:
                        parent[v]=parent[parent[v]]
                        v=parent[v]
                    return v
                for (a,b),x in zip(arcs,assignment):
                    if x==day:continue
                    i,j=root(a-1),root(b-1)
                    if i!=j:parent[i]=j;reach-=1
                assert reach==1
            if '--full' in sys.argv:
                a=subprocess.check_output([vis,inp,out],cwd=temp,text=True).strip()
                b=subprocess.check_output([ind,inp,out],cwd=temp,text=True).strip()
                assert a=='Score = '+r['score'] and b==r['score']+' 0'
            n+=1
assert n==len(F)*6
print("audit",n,'hash/capacity/all-day connectivity'+(' / official and independent' if '--full' in sys.argv else ''))
