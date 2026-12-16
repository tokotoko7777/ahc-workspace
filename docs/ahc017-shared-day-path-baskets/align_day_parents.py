#!/usr/bin/env python3
"""Check which day-subsets can be exactly inherited between two owner-created schedules."""
import argparse,csv,json,statistics
from pathlib import Path
p=argparse.ArgumentParser()
for a in ('manifest','work','log','result'):p.add_argument(a,type=Path)
p.add_argument('left');p.add_argument('right')
a=p.parse_args()
def maximum_match(w):
    n=len(w)
    # Hungarian potentials. Use negative overlap to convert max to min.
    u=[0]*(n+1);v=[0]*(n+1);owner=[0]*(n+1);via=[0]*(n+1)
    for nxt in range(1,n+1):
        owner[0]=nxt;cur=0;dist=[10**9]*(n+1);used=[False]*(n+1)
        while True:
            used[cur]=True;i=owner[cur]
            delta=10**9;j1=0
            for j in range(1,n+1):
                if used[j]:continue
                val=-w[i-1][j-1]-u[i]-v[j]
                if val<dist[j]:dist[j]=val;via[j]=cur
                if dist[j]<delta:delta=dist[j];j1=j
            for j in range(n+1):
                if used[j]:u[owner[j]]+=delta;v[j]-=delta
                else:dist[j]-=delta
            cur=j1
            if owner[cur]==0:break
        while cur:
            j=via[cur];owner[cur]=owner[j];cur=j
    return [owner[j]-1 for j in range(1,n+1)]
rows=json.loads(a.manifest.read_text())
ls={(k['file'],k['arm']):int(k['score']) for k in csv.DictReader(a.log.open())}
data=[]
for k in rows:
    f=k['file'];d=k['D']
    x,y=[list(map(lambda v:int(v)-1,(a.work/f'{f}.{arm}.{a.log.stem}.out').read_text().split())) for arm in (a.left,a.right)]
    assert len(x)==len(y)==k['M']
    costs=[[0]*d for _ in range(d)]
    for u,v in zip(x,y,strict=True):costs[u][v]+=1
    to=maximum_match(costs)
    z=[to[v] for v in y]
    between=[[] for _ in range(d)]
    for u,v in zip(x,z,strict=True):
        if u!=v:between[u].append(v);between[v].append(u)
    seen=set()
    components=[]
    for i in range(d):
        if i in seen:continue
        cc=[i];seen.add(i)
        for v in cc:
            for w in between[v]:
                if w not in seen:seen.add(w);cc.append(w)
        components.append(cc)
    nontrivial=[sorted(c) for c in components if len(c)>1]
    # For each component, A or B has exact capacity, valid full assignment,
    # no interference with the other components, same day's complete cost.
    data.append(dict(file=f,D=d,N=k['N'],M=k['M'],offset=to,
                     same=sum(u==v for u,v in zip(x,z,strict=True)),components=sorted(nontrivial),
                     days_in_components=sum(map(len,nontrivial)),largest=max((len(c) for c in nontrivial),default=0),
                     fixed_days=d-sum(map(len,nontrivial)),left=ls[(f,a.left)],right=ls[(f,a.right)]))
report=dict(left=a.left,right=a.right,cases=len(data),
            meaningful_crossover=sum(len(r['components'])>=2 for r in data),
            parent_changes=sum(r['M']-r['same'] for r in data),
            one_connected_conflict=sum(len(r['components'])==1 for r in data),
            median_fixed_days=statistics.median(r['fixed_days'] for r in data),per_case=data)
a.result.write_text(json.dumps(report,indent=2)+'\n')
print({k:v for k,v in report.items() if k!='per_case'})
