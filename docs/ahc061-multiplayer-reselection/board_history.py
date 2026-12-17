"""Read only the public prefix and prior development move tapes."""
from collections import defaultdict
import gzip,re,math
adj=[[10*(i+di)+(j+dj) for di,dj in ((0,1),(1,0),(-1,0),(0,-1)) if 0<=i+di<10 and 0<=j+dj<10] for i in range(10) for j in range(10)]
def history(src,tapes,file,arm,m,snapshot=False):
    raw=(src/'in'/(file+'.txt')).read_bytes().splitlines()[:11+m]
    n,mm,t,u=map(int,raw[0].split()); assert (n,mm,t)==(10,m,100)
    values=list(map(int,b' '.join(raw[1:11]).split()))
    loc=[int(z.split()[0])*10+int(z.split()[1]) for z in raw[11:]]
    owner=[-1]*100;level=[0]*100
    for p,c in enumerate(loc):owner[c]=p;level[c]=1
    moves=re.findall(rb'^Turn (.+)$',gzip.decompress((tapes/f'{file}-{arm}-0.log.gz').read_bytes()),re.M)
    assert len(moves)==100
    path=[]
    for line in moves:
        requested=list(map(int,line.split()))
        contenders=defaultdict(list)
        for p,a in enumerate(requested):contenders[a].append(p)
        for a,ps in contenders.items():
            if len(ps)>1 and owner[a] not in ps:continue
            p=ps[0] if len(ps)==1 else owner[a]
            if owner[a]==p:level[a]=min(level[a]+1,u)
            elif level[a]<2:owner[a]=p;level[a]=1
            else:level[a]-=1;continue
            loc[p]=a
        points=[0]*m
        for i,p in enumerate(owner):
            if p>=0:points[p]+=values[i]*level[i]
        rival=max(points[1:])
        lead=points.index(rival,1)
        free=[0]*m
        for p in (0,lead):
            q=[loc[p]];seen=set(q)
            for a in q:
                for b in adj[a]:
                    if owner[b]==p and b not in seen:q.append(b);seen.add(b)
            free[p]=sum(values[b]*level[b] for b in seen)
        path.append(dict(raw=math.floor(1e5*math.log2(1+points[0]/rival)+.5),us=points[0],top=rival,
            my_islands=points[0]-free[0],top_islands=rival-free[lead],leader=lead))
        if snapshot:path[-1]['pieces']=tuple(loc);path[-1]['cells']=(tuple(owner),tuple(level),values)
    return path
