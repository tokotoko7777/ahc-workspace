"""Research-only two existing groups. Plan every proposed question from public rectangles."""
from pathlib import Path
from functools import lru_cache
from itertools import combinations
from collections import defaultdict,Counter
import argparse,math,json
P=argparse.ArgumentParser()
P.add_argument("--trees",type=Path)
args=P.parse_args()
out=args.trees.open("w") if args.trees else None
from verify_path_certificate import mst
R=Path(__file__).resolve().parent.parent
D=R/'results/trace'
total=defaultdict(Counter)
def cuts(A,B,T):
    members=sorted(A|B);assert A&B==set()
    adj={u:[] for u in members}
    for i,j,w in T:adj[i].append(j);adj[j].append(i)
    size={}
    def dfs(u,v):
        s={u}
        for h in adj[u]:
            if h!=v:s.update(dfs(h,u))
        size[frozenset([u,v])]=s
        return s
    assert dfs(members[0],-1)==A|B
    for i,j,w in T:
        if (i in A)==(j in A):continue
        F=size[frozenset([i,j])]
        G=(A|B)-F
        if len(F)==len(A) and len(G)==len(B):yield i,j,w,F,G
        elif len(F)==len(B) and len(G)==len(A):yield i,j,w,G,F
for well in D.glob('[0-9]*.json'):
    z=json.loads(well.read_text())
    rec=z['record']
    folder=R/'dev'/rec['split']
    row=next(r for r in json.loads((folder/'manifest.json').read_text())['rows'] if r['seed']==rec['seed'])
    f=folder/'in'/(row['file']+'.txt')
    with f.open() as file:
        N,M,Q,L,W=map(int,file.readline().split());file.readline()
        mid=[]; boxes=[]
        for _ in range(N):
            a,b,c,d=map(int,file.readline().split());mid.append(((a+b)/2,(c+d)/2));boxes.append((a,b,c,d))
    groups={};tree={}
    for line in z['trace']:
        tag,*j=line.split()
        if tag=='D2GROUP':
            b,k,*l=map(int,j);groups[b]=set(l[:k]);tree[b]=list(zip(l[k::2],l[k+1::2],strict=True))
    neighbors=[]
    total[rec['split']].update(cases=1,groups=len(groups))
    w=lambda a,b:math.hypot(mid[a][0]-mid[b][0],mid[a][1]-mid[b][1])
    for a,A in groups.items():
        cc=[(min(w(*x) for x in [(min(A),min(B)),(max(A),max(B))]),b) for b,B in groups.items() if b!=a and len(A)+len(B)<=L]
        for _,b in sorted(cc)[:4]:
            if a<b:neighbors.append((a,b))
            else:neighbors.append((b,a))
    queries=[]
    for a,b in sorted(set(neighbors)):
        A,B=groups[a],groups[b]
        oldA=[(x,y,w(x,y)) for x,y in tree[a]]
        oldB=[(x,y,w(x,y)) for x,y in tree[b]]
        table=oldA+oldB+[(min(x,y),max(x,y),w(x,y)) for x in A for y in B]
        p={v:v for v in A|B}
        def find(x):
            if p[x]!=x:p[x]=find(p[x])
            return p[x]
        T=[]
        for x,y,d in sorted(table,key=lambda e:(e[2],e[0],e[1])):
            i,j=find(x),find(y)
            if i!=j:p[i]=j;T.append((x,y,d))
        best=0.0
        for x,y,d,F,G in cuts(A,B,T):
            if (F,G)==(A,B):continue
            best=max(best,sum(q[2] for q in oldA+oldB)-sum(q[2] for q in T)+d)
        if best>=0.01:queries.append((best,a,b))
    # No coordinates are used to select which groups to interrogate, or to pick
    # between possible cuts of the reply. Now replay the actual oracle response.
    xy=[tuple(map(int,line.split())) for line in f.read_text().splitlines()[N+2:]]
    m=total[rec['split']]
    m['forecast_positive']+=len(queries)
    def bound(i,j):
        a,b,c,d=boxes[i];e,f,g,h=boxes[j]
        return (math.isqrt(max(0,a-f,e-b)**2+max(0,c-h,g-d)**2),
          math.isqrt(max(b-e,f-a)**2+max(d-g,h-c)**2))
    # This interval-only rejection is checked against every planned neighbor,
    # including ones that the approximate tree does not recommend.
    for a,b in sorted(set(neighbors)):
        A,B=groups[a],groups[b]
        hi=max([bound(x,y)[1] for x,y in tree[a]+tree[b]]+[0])
        m["neighbors_eligible"]+=1
        if sum(bound(x,y)[0]<=hi for x in A for y in B)<2:
            m["interval_rejected"]+=1
            actual=mst(A|B,xy)
            assert sum((x in A)!=(y in A) for x,y,w in actual)==1
    selected=set()
    for _,a,b in sorted(queries,reverse=True)[:24]:
        A,B=groups[a],groups[b];T=mst(A|B,xy)
        if out:
            ids=sorted(A)+sorted(B);idx={x:i for i,x in enumerate(ids)}
            print(len(ids),len(A),*(c for x,y,_ in T for c in [idx[x],idx[y]]),file=out)
        before=sum(e[2] for e in mst(A,xy)+mst(B,xy))
        choice=[]
        m['questions']+=1
        for x,y,edge,F,G in cuts(A,B,T):
            if (F,G)==(A,B):continue
            rem=[t for t in T if t[:2]!=(x,y)]
            assert [t for t in rem if t[0] in F]==mst(F,xy)
            assert [t for t in rem if t[0] in G]==mst(G,xy)
            gain=before-sum(q[2] for q in rem);assert gain>=0
            choice.append((w(x,y),x,y,gain,len(F-A)))
        if choice:
            m['legal_changed_options']+=len(choice)
            gain,moves=max(choice)[-2:]
            m['posthoc_sum_selected_per_question']+=gain
            if a not in selected and b not in selected:
                selected.update([a,b]);m['disjoint_count']+=1
                m['disjoint_gain']+=gain;m['disjoint_member_moves']+=moves
print(json.dumps(total,indent=2))
