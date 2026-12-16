#!/usr/bin/env python3
"""Independent endpoint/obstruction diagnostics on frozen development schedules."""
from pathlib import Path
from collections import Counter
from replay import parse,replay
import json,sys
base=Path(sys.argv[1]);solutions=Path(sys.argv[2]);suffix=sys.argv[3]
sys.setrecursionlimit(3000)
rows=[]
for row in json.loads((base/'manifest.json').read_text()):
    f=row['file']
    raw=(base/'in'/f'{f}.txt').read_bytes();answer=(solutions/(f+suffix)).read_bytes()
    score,*_=replay(raw,answer)
    T,H,W,root,g,crops=parse(raw);N=H*W
    arr=list(map(int,answer.split()))
    used=set();occupied=[0]*N;wall=[0]*N;need=[[0]*N for _ in range(T+1)]
    early=0
    def bits(l,r):return (1<<(r+1))-(1<<l) if r>=l else 0
    for i,r,c,p in zip(arr[1::4],arr[2::4],arr[3::4],arr[4::4],strict=True):
        i-=1;v=r*W+c;s,d=crops[i];used.add(i);early+=s-p
        occupied[v]|=bits(p,d);wall[v]|=bits(p,d-1);need[p-1][v]=need[d][v]=1
    live=[0]*N;unsafe=[0]*N
    potential=0;portals=0;open_work=0;reachable_empty=0
    for d in range(T+1):
        closed=[mask>>d&1 for mask in wall]
        q=need[d];st=0;order=[-1]*N;low=[-1]*N
        def dfs(v,p):
            order[v]=len(count);count.append(v);low[v]=order[v]
            live[v]|=1<<d
            tot=q[v];bad=q[v]
            for u in g[v]:
                if u==p or closed[u]:continue
                if order[u]>=0:low[v]=min(low[v],order[u]);continue
                z=dfs(u,v)
                if low[u]>=order[v] and z:
                    bad=True
                low[v]=min(low[v],low[u])
                tot+=z
            if bad:unsafe[v]|=1<<d
            return tot
        count=[]
        if not closed[root]:assert dfs(root,-1)==sum(q)
        else:assert not any(q)
        reachable_empty+=len(count)
        open_work+=sum(q)
        portals+=sum(mask>>d&1 for mask in unsafe)
    types=Counter(c for i,c in enumerate(crops) if i not in used)
    counts=Counter()
    for v in range(N):
        if v==root:continue
        for (s,e),mult in types.items():
            counts['tested']+=1
            if occupied[v]&bits(s,e):
                counts['calendar']+=1;continue
            if not(live[v]>>(s-1)&1 and live[v]>>e&1):
                counts['endpoints']+=1;continue
            if unsafe[v]&bits(s,e-1):
                counts['blocking_existing_work']+=1;continue
            counts['strict_add_n']+=1
            counts['strict_add_value']+=e-s+1
    rows.append(row|dict(score=score,crop_reserved=sum(x.bit_count() for x in occupied),
                   earlier_planting_cost=early,live_phase_total=reachable_empty,
                   required_phase_total=open_work,single_cell_essential_total=portals,
                   **counts))
print(json.dumps(rows,indent=2))
