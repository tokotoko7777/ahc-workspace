#!/usr/bin/env python3
"""Counterfactual pair/single reassignments using the exact unchanged query tape.
Selection: only public center distances + the already-available answer trees.
Truth isolated to independent official-tape reconstruction and after selection QA.
"""
from collections import defaultdict
from itertools import combinations
from pathlib import Path
import argparse,gzip,hashlib,heapq,json,math
from compare_locked import mst,weights

def parse_case(raw):
    a=list(map(int,raw.split()))
    n,m,Q,L,W=a[:5]
    count=a[5:5+m]
    shape=a[5+m:5+m+4*n]
    loc=[((x+X)//2,(y+Y)//2) for x,X,y,Y in zip(*[iter(shape)]*4)]
    return n,count,loc

def tape(sizes,raw):
    p=iter(raw.splitlines())
    qs=[]
    for l in p:
        if l==b'!':break
        x=l.split()
        assert x[0]==b'?' and int(x[1])==len(x)-2
        qs.append(tuple(map(int,x[2:])))
    else:raise RuntimeError('missing output')
    g=[];e=[]
    for z in sizes:
        g.append(tuple(map(int,next(p).split())))
        e.append(tuple(tuple(map(int,next(p).split())) for _ in range(z-1)))
        assert len(g[-1])==z
    assert next(p,None) is None
    return qs,g,e

def unambiguous_arcs(n,group,queries):
    """Return valid new destinations for either endpoint keeping a pair.
    Each query containing old pair endpoints offers its first hop along
    the replacement path. No minimum estimated-score criterion here.
    """
    pair={frozenset(g):g for g in group if len(g)==2}
    keepable={v for g in group if len(g)<=2 for v in g}
    safe=defaultdict(set)
    checks=0
    for q,t in queries:
        adj={v:[] for v in q}
        for a,b in t:
            adj[a].append(b);adj[b].append(a)
        for e in (pair[x] for v,w in combinations(q,2) if (x:=frozenset((v,w))) in pair):
            a,b=e
            if a in adj[b]:continue
            parent={a:-1}
            stack=[a]
            for u in stack:
                for v in adj[u]:
                    if v not in parent:
                        parent[v]=u;stack.append(v)
            u=b;back={}
            while u!=a:
                back[parent[u]]=u
                u=parent[u]
            checks+=1
            for x,y in [(a,back[a]),(b,parent[b])]:
                if y in keepable:safe[x].add(y)
    return safe,checks

def optimize(n,groups,loc,arc):
    pair=[g for g in groups if len(g)==2]
    single=[g[0] for g in groups if len(g)==1]
    p=len(pair)
    if not p:return None
    def cost(a,b):
        x,y=loc[a];u,v=loc[b]
        return math.isqrt((x-u)**2+(y-v)**2)
    def max_matching(keepers,partners,arms):
        rhs=partners+single
        ix={v:i for i,v in enumerate(rhs)}
        # Min-cost perfect matching from a sparse nonnegative reduced
        # initialization. Feasibility is given by the unchanged pairing.
        S=0;N=2+p+len(rhs);T=N-1
        adj=[[] for _ in range(N)]
        def edge(i,j,c):
            a=[j,c,1,len(adj[j])];rev=[i,-c,0,len(adj[i])]
            adj[i].append(a);adj[j].append(rev)
        merit={}
        for i,(u,v) in enumerate(zip(keepers,partners)):
            opt={v:0}
            for w in arc[u]:
                if w in ix and w!=v:
                    opt[w]=max(1,cost(u,v)-cost(u,w))
            ceiling=max(opt.values())
            merit[i]=opt
            edge(S,i+1,0)
            for w,val in sorted(opt.items()):
                edge(i+1,1+p+ix[w],ceiling-val)
        for j in range(len(rhs)):edge(1+p+j,T,0)
        if arms=='greedy':
            # Strong same-evidence control: best disjoint clear one- and
            # two-pair augmentations; no extra information or larger scope.
            zz=partners[:]
            idle=set(single)
            lock=set()
            while True:
                win=(0,0,0,0);action=None
                for i,z in enumerate(zz):
                    if i in lock:continue
                    for v,k in merit[i].items():
                        if v in idle and (k,-i,-v,0)>win:
                            win=(k,-i,-v,0);action=(i,v,-1)
                    for j in range(i):
                        if j in lock:continue
                        b=merit[i].get(zz[j],0);a=merit[j].get(z,0)
                        if a and b and (a+b,-i,-j,0)>win:
                            win=(a+b,-i,-j,0);action=(i,0,j)
                if action is None:break
                i,v,j=action;lock.add(i)
                if j<0:
                    idle.remove(v);idle.add(zz[i]);zz[i]=v
                else:
                    lock.add(j);zz[i],zz[j]=zz[j],zz[i]
            return sum(merit[i][v] for i,v in enumerate(zz)),zz
        pi=[0]*N
        for _ in range(p):
            dist=[10**16]*N;dist[0]=0
            q=[(0,0)];prev=[None]*N
            while q:
                l,u=heapq.heappop(q)
                if l!=dist[u]:continue
                for i,(v,c,cap,_) in enumerate(adj[u]):
                    if not cap:continue
                    w=c+pi[u]-pi[v]
                    assert w>=0
                    if l+w<dist[v]:
                        dist[v]=l+w;prev[v]=(u,i);heapq.heappush(q,(l+w,v))
            assert prev[T] is not None
            for i,d in enumerate(dist):
                if d<10**16:pi[i]+=d
            u=T
            while u!=S:
                v,i=prev[u];x=adj[v][i];assert x[2]==1
                x[2]=0;adj[u][x[3]][2]=1;u=v
        zz=[]
        for i in range(p):
            x=[rhs[e[0]-p-1] for e in adj[i+1] if p+1<=e[0]<T and e[2]==0]
            assert len(x)==1
            zz.append(x[0])
        return sum(merit[i][v] for i,v in enumerate(zz)),zz
    def assign(direction,mode):
        k=[];o=[]
        for g in pair:
            a,b=sorted(g)
            if direction in (2,3) and len(arc[b])>len(arc[a]):a,b=b,a
            if direction&1:a,b=b,a
            k.append(a);o.append(b)
        v,z=max_matching(k,o,mode)
        assert len(set(z))==len(z)
        for a,b,c in zip(k,o,z):assert b==c or c in arc[a]
        return v,k,o,z
    ans={}
    for mode in ('greedy','exact'):
        v,k,o,z=max((assign(l,mode) for l in range(4)),key=lambda x:x[0])
        ans[mode]=(v,k,o,z)
    assert ans['exact'][0]>=ans['greedy'][0]
    return ans

def main():
    p=argparse.ArgumentParser()
    p.add_argument('root',type=Path)
    p.add_argument('trial',type=Path)
    p.add_argument('out',type=Path)
    a=p.parse_args()
    r=a.root
    manifest=json.loads((r/'dev/original.json').read_text())
    out=[]
    for v in manifest:
        name=v['split']+'-'+v['file']
        f=a.trial/(name+'-base.out.gz')
        if not f.is_file():continue
        raw=(r/'dev'/v['split']/'in'/(v['file']+'.txt')).read_bytes()
        assert hashlib.sha256(raw).hexdigest()==v['sha256']
        n,size,loc=parse_case(raw)
        _,d=weights(raw)
        queries,group,orig=tape(size,gzip.decompress(f.read_bytes()))
        ans=unambiguous_arcs(n,group,[(q,mst(q,d)) for q in queries])
        arc,checks=ans
        arm=optimize(n,group,loc,arc)
        sc=sum(d(*e) for x in orig for e in x)
        z=dict(name=name,M=int(v['M']),L=int(v['L']),W=int(v['W']),
                 score=sc,queries=len(queries),pair=sum(len(g)==2 for g in group),
                 singles=sum(len(g)==1 for g in group),
                 arcs=sum(len(a) for a in arc.values()),proved_paths=checks,arms={})
        for typ,(value,k,o,x) in (arm or {}).items():
            matches=[(va,vb,vc) for va,vb,vc in zip(k,o,x) if vb!=vc]
            assert all(d(c,b)<=d(c,a) for c,a,b in matches)
            saving=sum(d(c,a)-d(c,b) for c,a,b in matches)
            original_free={w for g in group if len(g)==1 for w in g}
            free=sorted(({v for g in group if len(g)<=2 for v in g}-set(k))-set(x))
            assert len(free)==len(original_free)
            changed=len(matches)
            z['arms'][typ]={'saved':saving,'moved':changed,'merit':value,'witness':matches}
        print(name,z['arcs'],*(z['arms'].get(m,{}).get('saved',0) for m in ['greedy','exact']),flush=True)
        out.append(z)
    meta=dict(rows=len(out),positive=sum(z['arms'].get('exact',{}).get('saved',0)>0 for z in out),
        any_arc=sum(z['arcs']>0 for z in out),query_total=sum(z['queries'] for z in out),
        total=sum(z['score'] for z in out),
        saving={k:sum(z['arms'].get(k,{}).get('saved',0) for z in out) for k in ['greedy','exact']})
    a.out.write_text(json.dumps({'summary':meta,'cases':out},indent=2)+'\n')
    print(json.dumps(meta))

if __name__=='__main__':
    main()

