#!/usr/bin/env python3
"""Fixed-tree counterfactual, *not* another interactive score. Development only."""
from pathlib import Path
from math import isqrt
from hashlib import sha256
from collections import deque
from functools import lru_cache
import csv,sys,gzip
sys.path.insert(0,str(Path(__file__).resolve().parent.parent/'tests'))
from verify_path_certificate import mst
root=Path(__file__).resolve().parent.parent
def windows(groups,boxes,L):
    @lru_cache(None)
    def nominal(i,j):
        a,b,c,d=boxes[i];e,f,g,h=boxes[j]
        return isqrt(((a+b)//2-(e+f)//2)**2+((c+d)//2-(g+h)//2)**2)
    def span(i):
        a,b,c,d=boxes[i];return max(b-a,d-c)
    candidates={}
    for gi,cities,roads in groups:
        if len(cities)<=L:continue
        adj={v:[] for v in cities}
        for x,y in roads:adj[x].append(y);adj[y].append(x)
        for r in cities:
            # Grow connected vertices near the root, one active frontier edge at a time.
            S={r};border=[(nominal(r,v),v,r) for v in adj[r]]
            edges=[]
            while len(S)<L:
                key,v,p=min(border);border.remove((key,v,p))
                assert v not in S;S.add(v);edges.append((v,p))
                border.extend((nominal(r,z),z,v) for z in adj[v] if z!=p)
            ids=tuple(sorted(S))
            if ids in candidates:continue
            # Public criterion: longest centre-weighted fundamental-cycle discount,
            # with a prior for the ambiguity of the endpoints. No xy argument.
            gain=0
            for x in S:
                stack=[(x,-1,0,0)]
                while stack:
                    u,p,cost,k=stack.pop()
                    if k>=2 and x<u:
                        gain=max(gain, cost-nominal(x,u)+(span(x)+span(u))//5)
                    stack.extend((z,u,max(cost,nominal(u,z)),k+1) for z in adj[u] if z in S and z!=p)
            candidates[ids]=(gain,gi,tuple(edges))
    used=set();chosen=[]
    for ids,(gain,gi,edges) in sorted(candidates.items(),key=lambda z:(-z[1][0],z[0])):
        if used.isdisjoint(ids):
            chosen.append((ids,gi,edges));used.update(ids)
    return chosen
def measure(p,r):
    split=p.stem.split('-')[1];k=r['file']
    data=(root/'dev'/split/'in'/(k+'.txt')).read_bytes()
    out=gzip.decompress((root/'raw'/p.stem/(k+'-nominee.out.gz')).read_bytes())
    assert sha256(data).hexdigest()==r['input_sha'] and sha256(out).hexdigest()==r['output_sha']
    lines=data.splitlines();n,m,Q,L,w=map(int,lines[0].split())
    sizes=list(map(int,lines[1].split()));boxes=[tuple(map(int,t.split())) for t in lines[2:n+2]]
    tape=out.splitlines();ask=tape.index(b'!');assert ask==int(r['queries'])<=Q
    groups=[];at=ask+1
    for g,size in enumerate(sizes):
        cities=list(map(int,tape[at].split()))
        roads=[tuple(map(int,t.split())) for t in tape[at+1:at+size]];at+=size
        groups.append((g,cities,roads))
    candidates=windows(groups,boxes,L)
    # Compute connected local slack *after* filtering and freezing the windows.
    # This is exact MST accounting, not an online call. Never add to the reported score.
    xy=[tuple(map(int,v.split())) for v in lines[n+2:]]
    def price(u,v):
        x,y=xy[u];a,b=xy[v];return isqrt((x-a)**2+(y-b)**2)
    gain=[]
    if '--treelet-tape' in sys.argv:
        # Offline checker only. Emit replies for *already frozen* windows to
        # verify the tree transformation in C++; no score is counted.
        print(n,n-m,len(candidates))
        for x,y in xy:print(x,y)
        for _,_,roads in groups:
            for x,y in roads:print(x,y)
    for ids,g,old in candidates:
        assert len(ids)==L and len(old)==L-1
        v=sum(price(a,b) for a,b in old)-sum(d for _,_,d in mst(ids,xy))
        assert v>=0
        if '--treelet-tape' in sys.argv:
            print(len(ids),v,*ids)
            for x,y,_ in mst(ids,xy):print(x,y)
        gain.append(v)
    gap=int(r['score'])-int(r['final_mst'])
    assert sum(gain)<=gap
    return dict(split=split,file=k,m=m,l=L,score=int(r['score']),wire_gap=gap,free=Q-ask,components=len(gain),nonzero=sum(v>0 for v in gain),fit_free=min(Q-ask,len(gain)),free_slack=sum(gain[:Q-ask]),all_slack=sum(gain),top12_slack=sum(gain[:12]),top24_slack=sum(gain[:24]))
z=[]
for p in sorted((root/'results').glob('v5-d5_*.csv')):
    for r in csv.DictReader(p.open()):
        if r['arm']=='nominee':z.append(measure(p,r))
assert len(z)==46
if '--treelet-tape' in sys.argv:sys.exit(0)
with (root/'results/connected-development.csv').open('w') as f:
    w=csv.DictWriter(f,fieldnames=list(z[0]),lineterminator='\n');w.writeheader();w.writerows(z)
for s in ['all']+sorted(set(x['split'] for x in z)):
    print(s,{k:sum(x[k] for x in z if s=='all' or x['split']==s) for k in list(z[0])[4:]})
