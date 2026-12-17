#!/usr/bin/env python3
"""Root-first deterministic preflight/tape stages; no candidate distance evaluation."""
import hashlib,heapq,json,os
from dataclasses import dataclass
from pathlib import Path
MASK=(1<<64)-1
INF=10**9
ARMS=('A','Arot','B','C')

def digest(data):return hashlib.sha256(data).hexdigest()
def sha(p):return digest(p.read_bytes())
def canonical(data):return json.dumps(data,sort_keys=True,ensure_ascii=False,indent=2)+'\n'
def put(p,x):
    with p.open('x') as f:f.write(canonical(x))
def get(p):return json.loads(p.read_text())

@dataclass
class Graph:
    n:int
    m:int
    D:int
    K:int
    edge:list
    xy:list

def load_graph(path):
    raw=[tuple(map(int,l.split())) for l in path.read_text().splitlines()]
    n,m,D,K=raw[0];assert 20<=n<=1000 and m>0 and D>=3 and K>0 and len(raw)==1+m+n
    assert n<500 or os.environ.get('AHC017_ROOT_STUDY_APPROVED_NATURAL')=='reserved-root-study'
    e=[(u-1,v-1,w) for u,v,w in raw[1:m+1]];xy=raw[m+1:]
    assert all(0<=u<v<n and 1<=w<=1000000 for u,v,w in e)
    assert len(xy)==n and all(len(p)==2 and all(0<=c<=1000 for c in p) for p in xy)
    return Graph(n,m,D,K,e,xy)

def make_adj(g,when=None,closed=None):
    a=[[] for _ in range(g.n)]
    for i,(u,v,w) in enumerate(g.edge):
        if when is None or when[i]!=closed:a[u].append((v,w));a[v].append((u,w))
    return a

def ss(adj,s):
    d=[INF]*len(adj);d[s]=0;h=[(0,s)]
    while h:
        u,a=heapq.heappop(h)
        if u!=d[a]:continue
        for b,w in adj[a]:
            v=u+w
            if v<d[b]:d[b]=v;heapq.heappush(h,(v,b))
    return d

def snapshot(path,g):
    z=path.read_text().splitlines(); head=z[0].split()
    assert len(z)==3 and head[0]=='S' and int(head[1])==2048*57//100
    assert len(head)==g.m+3 and int(head[2])==g.m
    when=list(map(int,head[3:]));assert all(0<=t<g.D for t in when)
    for day in range(g.D):
        assert when.count(day)<=g.K
        adj=make_adj(g,when,day);seen={0};walk=[0]
        for s in walk:
            for u,_ in adj[s]:
                if u not in seen:seen.add(u);walk.append(u)
        assert len(seen)==g.n,'frozen snapshot disconnected'
    roots=[]
    for l in z[1:]:
        x=list(map(int,l.split()));assert x[0]==20 and len(x)==41
        r=list(zip(x[1::2],x[2::2],strict=True));assert len({u for u,w in r})==20
        assert all(0<=u<g.n and w>0 for u,w in r) and sum(w for u,w in r)==g.n
        roots.append(r)
    return when,*roots

def sq(a,b):return (a[0]-b[0])**2+(a[1]-b[1])**2
def median2(z):
    a=sorted(z);n=len(a);return a[(n-1)//2]+a[n//2]
def cells(g,A):
    own=[[] for _ in range(20)]
    for v,p in enumerate(g.xy):
        i=min(range(20),key=lambda j:(sq(p,g.xy[A[j][0]]),j))
        own[i].append(v)
    assert all(len(z)==A[i][1] for i,z in enumerate(own))
    rest=set(range(20));partners=[]
    while rest:
        j,k=min(((j,k) for j in rest for k in rest if A[j][0]<A[k][0]),
          key=lambda p:(sq(g.xy[A[p[0]][0]],g.xy[A[p[1]][0]]),A[p[0]][0],A[p[1]][0]))
        partners.append((j,k));rest.remove(j);rest.remove(k)
    assert len(partners)==10
    return own,partners

def midranks(exposure):
    b=sorted(exposure,key=lambda a:a[0]);o={};n=len(b)
    if n==1:return {b[0][1]:500000}
    i=0
    while i<n:
        j=i+1
        while j<n and b[j][0]==b[i][0]:j+=1
        v=10**6*(2*i+j-i-1)//(2*(n-1))
        for _,x in b[i:j]:o[x]=v
        i=j
    return o

def calibrated(g,when):
    # Anchor order: left, right, bottom, top. Exactly 4x(1+3) row SSSP.
    xy=g.xy;unused=set(range(g.n));ans=[];anchors=[]
    full=make_adj(g)
    days=[0,(g.D+1)//2-1,g.D-1];assert len(set(days))==3
    days_adj=[make_adj(g,when,t) for t in days]
    cuts=[median2(v[d] for v in xy) for d in (0,1)]
    for axis,sign in ((0,1),(0,-1),(1,1),(1,-1)):
        u=min(unused,key=lambda v:(sign*xy[v][axis],v));unused.remove(u);anchors.append(u)
        b=ss(full,u);a=[ss(h,u) for h in days_adj]
        assert all(a0>=d and a0<INF for e in a for d,a0 in zip(b,e,strict=True))
        order=sorted(range(g.n),key=lambda v:(b[v],v))
        p={}
        for u0,v0 in zip((0,g.n//3,2*g.n//3),(g.n//3,2*g.n//3,g.n)):
            obj=[(sum(t[v] for t in a)-3*b[v],v) for v in order[u0:v0]]
            p.update(midranks(obj))
        assert len(p)==g.n
        ans.append(p)
    counts=[ans[1 if 2*x<=cuts[0] else 0][v]+ans[3 if 2*y<=cuts[1] else 2][v] for v,(x,y) in enumerate(xy)]
    return counts,anchors,cuts

def two_arms(g,A,F):
    own,partners=cells(g,A);B=[];C=[];cells_dump=[]
    for u,v in partners:
        zone=own[u]+own[v];assert len(zone)>=2
        p=g.xy[A[u][0]];q=g.xy[A[v][0]]
        dx=q[0]-p[0];dy=q[1]-p[1]
        proj=lambda i:dx*g.xy[i][0]+dy*g.xy[i][1]
        order0=sorted(zone,key=lambda i:(proj(i),i))
        order1=sorted(zone,key=lambda i:(F[i],proj(i),i))
        k=len(zone)//2
        def medoid(vs):
            m=len(vs);sx=sum(g.xy[i][0] for i in vs);sy=sum(g.xy[i][1] for i in vs)
            u=min(vs,key=lambda i:((m*g.xy[i][0]-sx)**2+(m*g.xy[i][1]-sy)**2,i))
            return (u,m)
        B.extend([medoid(order0[:k]),medoid(order0[k:])])
        C.extend([medoid(order1[:k]),medoid(order1[k:])])
        cells_dump.append(dict(old_cells=[u,v],count=len(zone),halves=[k,len(zone)-k],
            risk_varies=len({F[i] for i in zone})>1))
    assert len(B)==len(C)==20 and sum(q for u,q in B)==sum(q for u,q in C)==g.n
    return B,C,cells_dump

def freeze_roots(inp,snap,out):
    g=load_graph(inp);x,A,Arot=snapshot(snap,g)
    risk,anchors,cuts=calibrated(g,x)
    B,C,groups=two_arms(g,A,risk)
    assert two_arms(g,A,[0]*g.n)[0]==B==two_arms(g,A,[0]*g.n)[1]
    table=dict(A=A,Arot=Arot,B=B,C=C)
    put(out/'roots.json',dict(input_sha=sha(inp),snapshot_sha=sha(snap),roots=table,
      anchors=anchors,median_cut_times_two=cuts,old_site_pairs=groups,
      calibration_source_rows=16,phase_fixed_proposals=1167, exposure_count=risk,
      work_mode='preproposal only'))
    with (out/'roots.txt').open('x') as f:
        for name in ARMS:f.write(' '.join(str(x) for u,w in table[name] for x in (u,w))+'\n')
    put(out/'ROOT_RECEIPT.json',dict(input_sha=sha(inp),snapshot_sha=sha(snap),
               roots_sha=sha(out/'roots.json'),root_table_sha=sha(out/'roots.txt'),stage='before_tape'))

class Rng:
    def __init__(self,seed):self.x=seed
    def next(self):
        # Exactly frozen SearchRng::next: 64-bit xorshift, then 32-bit unsigned.
        z=self.x
        z^=(z<<13)&MASK;z^=z>>7;z^=(z<<17)&MASK
        self.x=z
        return (z>>23)&0xffffffff

def fixed_tape(inp,snap,root_receipt,out):
    # Reads graph, assignment and a root-stage hash receipt; not root IDs/values.
    g=load_graph(inp)
    with snap.open() as sf:head=sf.readline().split()
    assert head[0]=='S' and int(head[1])==1167 and len(head)==g.m+3 and int(head[2])==g.m
    x=list(map(int,head[3:]));assert all(0<=k<g.D for k in x)
    f=get(root_receipt)
    assert f['stage']=='before_tape' and f['input_sha']==sha(inp) and f['snapshot_sha']==sha(snap)
    assert all(len(f[k])==64 for k in ('roots_sha','root_table_sha'))
    picked=[];used=set();attempts={}
    load=[x.count(k) for k in range(g.D)]
    def rng(tag):
        return Rng(int.from_bytes(hashlib.sha256(('AHC017/roots20/20261217/'+tag+'/'+sha(inp)).encode()).digest()[:8],'big'))
    def take(a,b,layer,axis):
        p=tuple(sorted((a,b)))
        if a==b or x[a]==x[b] or p in used:return False
        used.add(p);picked.append(dict(id=len(picked),a=a,b=b,old_days=[x[a],x[b]],layer=layer,axis=axis))
        return True
    r=rng('legacy-uniform-swap');A=0
    for tries in range(1,4097):
        a,b=r.next()%g.m,r.next()%g.m
        if not (r.next()%7==0 and load[x[b]]<g.K) and take(a,b,'legacy',-1):
            A+=1
            if A==6:break
    attempts['legacy']=tries
    assert A==6
    T=median2(v[0] for v in g.xy),median2(v[1] for v in g.xy)
    pools=[[i for i,(a,b,_) in enumerate(g.edge) if
           (2*g.xy[a][k]<=T[k])!=(2*g.xy[b][k]<=T[k])] for k in (0,1)]
    assert all(len(p)>1 for p in pools)
    RG=[rng('cut-x'),rng('cut-y')];tr=[0,0]
    for _ in range(3):
        for k in (0,1):
            p=pools[k];r=RG[k]
            while tr[k]<4096:
                a,b=p[r.next()%len(p)],p[r.next()%len(p)];tr[k]+=1
                if take(a,b,'cut',k):break
            else:raise ValueError('cut tape too few distinct feasible-label swaps')
    attempts.update(cut_x=tr[0],cut_y=tr[1])
    assert len(picked)==12
    put(out/'tape.json',dict(candidates=picked,receipt_sha=sha(root_receipt),attempts=attempts))
    with (out/'tape.txt').open('x') as fout:
        fout.write('12\n'+''.join(f"{r['a']} {r['b']} {0 if r['layer']=='legacy' else 1}\n" for r in picked))
    put(out/'TAPE_RECEIPT.json',dict(input_sha=sha(inp),snapshot_sha=sha(snap),roots_sha=f['roots_sha'],
      root_table_sha=f['root_table_sha'],tape_sha=sha(out/'tape.json'),tape_table_sha=sha(out/'tape.txt'),
      no_predictions_computed=True))
