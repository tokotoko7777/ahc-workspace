import heapq, random, collections
rng=random.Random(170217)
count=collections.Counter()
def dijkstra(adj,root,closed):
    n=len(adj);d=[10**10]*n;p=[-1]*n;via=[-1]*n
    d[root]=0;q=[(0,root)]
    while q:
        z,x=heapq.heappop(q)
        if d[x]!=z:continue
        for y,w,e in adj[x]:
            if e not in closed and z+w<d[y]:
                d[y]=z+w;p[y]=x;via[y]=e;heapq.heappush(q,(z+w,y))
    return d,p,via
for _ in range(480):
    n=rng.randrange(6,36)
    ends=[(i,(i+1)%n) for i in range(n)]
    ends+=[tuple(rng.sample(range(n),2)) for j in range(rng.randrange(4,2*n))]
    adj=[[] for j in range(n)]
    for i,(a,b) in enumerate(ends):
        w=rng.randrange(1,70)
        adj[a].append((b,w,i));adj[b].append((a,w,i))
    root=rng.randrange(n)
    d0,p0,e0=dijkstra(adj,root,set())
    kids=[[] for j in range(n)]
    for j in range(n):
        if p0[j]>=0:kids[p0[j]].append(j)
    for i in range(40):
        a,b=rng.sample(range(len(ends)),2);closed={a,b}
        d1,p1,e1=dijkstra(adj,root,{a});d2,p2,e2=dijkstra(adj,root,{b})
        both,_,_=dijkstra(adj,root,closed)
        h=[max(a,b) for a,b in zip(d1,d2)]
        assert all(j<=k for j,k in zip(h,both))
        if max(h)>=10**10:continue
        check={j for j in range(n) if h[j]!=d0[j]}
        check|={child for j in tuple(check) for child in kids[j]}
        check|={j for j in range(n) if e0[j] in closed}
        def tight(u):
            return u==root or any(e not in closed and h[v]+w==h[u] for v,w,e in adj[u])
        dense=all(tight(u) for u in range(n))
        sparse=all(tight(u) for u in check)
        assert dense==sparse==(h==both)
        count['tests']+=1;count['exact']+=dense;count['scan_vertices']+=len(check);count['vertices']+=n
print(dict(count))
