import collections, statistics, sys
from pathlib import Path
def read(p):
    a,*walls=p.read_text().splitlines()
    sy,sx,gy,gx=map(int,a.split()[:4]); s,g=sy*20+sx,gy*20+gx
    v=[[] for _ in range(400)]
    for y in range(20):
        for x in range(20):
            i=y*20+x
            for c,j in [(x<19 and walls[y][x]=='0',i+1),
                        (y<19 and walls[20+y][x]=='0',i+20)]:
                if c:v[i].append(j);v[j].append(i)
    return v,s,g
def dist(adj,s,ban=-1):
    Q=collections.deque([s]);d=[400]*400;d[s]=0
    while Q:
        u=Q.popleft()
        for v in adj[u]:
            if v!=ban and d[v]==400:d[v]=1+d[u];Q.append(v)
    return d
for folder in sys.argv[1:]:
    rows=[]
    for p in sorted(Path(folder).glob('*.txt')):
        adj,s,g=read(p);a,b=dist(adj,s),dist(adj,g);d=a[g]
        on=[i for i in range(400) if i not in (s,g) and a[i]+b[i]==d]
        # Project each vertex removed onto its start-goal distance penalty.
        detours=[dist(adj,s,i)[g] for i in on]
        inner=[(i,j) for i,j in zip(on,detours) if a[i]>=6 and b[i]>=6]
        rows.append((sum(j==400 for j in detours),sum(j==400 for i,j in inner),sum(j>=d+6 for i,j in inner),len(on),d))
    print(folder,len(rows))
    for label, values in zip(['mandatory','mandatory inner','detour at least 6 inner','shortest-union cells','dist'],zip(*rows)):
        print(label,'nonzero',sum(x>0 for x in values),'median',statistics.median(values),'max',max(values))
