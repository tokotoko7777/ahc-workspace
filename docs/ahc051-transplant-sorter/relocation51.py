#!/usr/bin/env python3
"""Fixed-board exact relocation/rewire diagnostic for AHC051, no formal seeds."""
import argparse
import hashlib
import json
import runpy
from dataclasses import dataclass
from pathlib import Path
import numpy as np

EPS = 1e-11

@dataclass
class Input:
    text: bytes
    n: int
    m: int
    k: int
    xy: object
    p: object

def instance(text):
    t = text.splitlines()
    n,m,k = map(int,t[0].split())
    xy = np.array([list(map(int,s.split())) for s in t[1:n+m+1]]+[[0,5000]], dtype=np.int64)
    p = np.array([list(map(float,s.split())) for s in t[n+m+1:]], dtype=np.float64)
    assert p.shape == (k,n)
    return Input(text,n,m,k,xy,p)

@dataclass
class Plan:
    ident: tuple
    root: int
    g: tuple

def parse_plan(text,n,m):
    t = [tuple(map(int,r.split())) for r in text.splitlines()]
    assert len(t)==m+2 and sorted(t[0])==list(range(n)) and len(t[1])==1
    return Plan(t[0],t[1][0],(None,)*n+tuple(None if x==(-1,) else x for x in t[2:]))

def serialize(z,n):
    return (' '.join(map(str,z.ident))+'\n'+str(z.root)+'\n'+'\n'.join(
        '-1' if row is None else ' '.join(map(str,row)) for row in z.g[n:])+'\n').encode()

class Context:
    def __init__(self,x,z):
        self.x,self.z = x,z
        end = x.n+x.m
        self.nodes = list(range(x.n))+[u for u in range(x.n,end) if z.g[u] is not None]
        self.free = [u for u in range(x.n,end) if z.g[u] is None]
        self.edges = [(end,z.root)]+[(u,v) for u in self.nodes if u>=x.n for v in z.g[u][1:]]
        self.par = [[] for _ in x.xy]
        adj = [[] for _ in x.xy]
        for a,b in self.edges:
            self.par[b].append(a);adj[a].append(b)
        degree = list(map(len,self.par))
        order = [u for u in self.nodes+[end] if not degree[u]]
        for u in order:
            for v in adj[u]:
                degree[v] -= 1
                if degree[v]==0: order.append(v)
        assert len(order) == len(self.nodes)+1
        self.f = np.zeros((end+1,x.n)); self.f[end,:]=1
        self.v = np.zeros_like(self.f)
        self.v[np.arange(x.n),z.ident]=1
        for u in order:
            if u==end: self.f[z.root]+=self.f[u]
            elif u>=x.n:
                k,a,b=z.g[u]; self.f[a]+=self.f[u]*x.p[k];self.f[b]+=self.f[u]*(1-x.p[k])
        for u in order[::-1]:
            if u==end: self.v[u]=self.v[z.root]
            elif u>=x.n:
                k,a,b=z.g[u]; self.v[u]=x.p[k]*self.v[a]+(1-x.p[k])*self.v[b]
        self.whole = float(self.v[end].sum())

    def ancestors(self,u):
        ban={u}
        todo=[u]
        for w in todo:
            for a in self.par[w]:
                if a not in ban: ban.add(a);todo.append(a)
        return ban

class Visibility:
    def __init__(self,xy,edges):
        self.xy=xy
        self.edges=np.array(sorted(set(tuple(sorted(e)) for e in edges)),dtype=np.int64).reshape(-1,2)
        self.a,self.b=self.edges.T
        A,B=xy[self.a],xy[self.b]
        self.AX,self.AY=A.T;self.BX,self.BY=B.T
        self.EX,self.EY=(B-A).T
        self.minx=np.minimum(self.AX,self.BX);self.maxx=np.maximum(self.AX,self.BX)
        self.miny=np.minimum(self.AY,self.BY);self.maxy=np.maximum(self.AY,self.BY)
        self.segments=0;self.logical_pairs=0;self.box_pairs=0;self.side_pairs=0;
    def common_end(self,s,t):
        # Nonsense references filtered by caller, but s==t is never a real segment.
        return (self.a==t)|(self.b==t)|(np.asarray(s)[:,None]==self.a)|(np.asarray(s)[:,None]==self.b)
    def visible(self,s,t):
        s=np.asarray(s,dtype=np.int64)
        self.segments+=len(s);self.logical_pairs+=len(s)*len(self.edges)
        tX,tY=self.xy[t]
        sX,sY=self.xy[s].T; sX=sX[:,None];sY=sY[:,None]
        box=((np.maximum(sX,tX)>=self.minx)&(np.minimum(sX,tX)<=self.maxx)&
             (np.maximum(sY,tY)>=self.miny)&(np.minimum(sY,tY)<=self.maxy))
        box &= ~self.common_end(s,t)
        self.box_pairs+=int(box.sum())
        if not np.any(box): return s!=t
        y0=self.EX*(tY-self.AY)-self.EY*(tX-self.AX)
        y1=self.EX*(sY-self.AY)-self.EY*(sX-self.AX)
        box &= (y0*y1<=0)
        self.side_pairs+=int(box.sum())
        if not np.any(box): return s!=t
        dx=tX-sX;dy=tY-sY
        z0=dx*(self.AY-sY)-dy*(self.AX-sX)
        z1=dx*(self.BY-sY)-dy*(self.BX-sX)
        return (s!=t)&~np.any(box & (z0*z1<=0),axis=1)

@dataclass(frozen=True)
class Move:
    delta: float = 0.
    u: int = -1
    s: int = -1
    k: int = -1
    a: int = -1
    b: int = -1
    neutral: bool = True

def apply(z,ctx,move):
    m=move
    if m.u<0: return z
    g=list(z.g);rt=z.root
    if m.u!=m.s:
        g[m.u]=None
        for a in set(ctx.par[m.u]):
            if a==len(g): rt=m.s;continue
            t,l,r=g[a];g[a]=(t,m.s if l==m.u else l,m.s if r==m.u else r)
    g[m.s]=(m.k,m.a,m.b)
    return Plan(z.ident,rt,tuple(g))

def local(ctx,u,slots):
    x,z=ctx.x,ctx.z
    old_t,old_a,old_b=z.g[u]
    s=np.asarray([u]+slots,dtype=np.int64)
    kept=[(a,b) for a,b in ctx.edges if a!=u and b!=u]
    vis=Visibility(x.xy,kept)
    nsite=len(s)
    for a in sorted(set(ctx.par[u])):
        s=s[vis.visible(s,a)]
    assert len(s)>0 and s[0]==u
    ingress_pairs=vis.logical_pairs; ingress_segments=vis.segments; ingress_sites=len(s)
    forbidden=ctx.ancestors(u)
    t=np.array([q for q in ctx.nodes if q not in forbidden],dtype=np.int64)
    can=np.stack([vis.visible(s,int(q)) for q in t],axis=1)
    # Both inner ports share s with every new incident edge, so no other pair check is needed.
    # Old targets are present in the target set of every layout (but may not be visible).
    a,b=(np.searchsorted(t,w) for w in [old_a,old_b])
    neutral=can[:,a]&can[:,b]
    assert neutral[0]
    if not np.all(can.any(1)):
        ok=can.any(1);s=s[ok];can=can[ok];neutral=neutral[ok]
    flow=ctx.f[u];V=ctx.v[t]
    L=(x.p*flow) @ V.T
    R=((1-x.p)*flow) @ V.T
    base=L[old_t,a]+R[old_t,b]
    uniq,labels=np.unique(can,axis=0,return_inverse=True)
    score=np.empty(len(uniq)); pick=[]
    for i,mask in enumerate(uniq):
        js=np.flatnonzero(mask)
        left=L[:,js];right=R[:,js]
        aa=left.argmax(1);bb=right.argmax(1)
        q=np.arange(x.k)
        val=left[q,aa]+right[q,bb]
        k=int(val.argmax())
        score[i]=val[k]-base
        pick.append((k,int(t[js[aa[k]]]),int(t[js[bb[k]]])))
    gain=score[labels]
    result=[]
    for indices in (np.array([0]),np.flatnonzero(neutral),np.arange(len(s))):
        v=max(gain[indices]);i=int(indices[np.flatnonzero(gain[indices]>=v-EPS)[0]])
        j=labels[i]
        assert can[i,np.searchsorted(t,pick[j][1])] and can[i,np.searchsorted(t,pick[j][2])]
        result.append(Move(float(gain[i]),u,int(s[i]),*pick[j],bool(neutral[i])) if gain[i]>EPS else Move())
    diagnostic=dict(u=u, ingress=len(set(ctx.par[u])), targets=len(t), sites=nsite,
                    sites_target=len(s), neutral_sites=int(neutral.sum()), masks=len(uniq),
                    old_visibility=int(can[0].sum()), visible_options=int(can.sum()),
                    best_delta=tuple(m.delta for m in result))
    return result,diagnostic

def search(x,z,sources=None,allow=None,only_fixed=False):
    c=Context(x,z)
    choices=[Move() for _ in range(3)]
    diags=[]
    for u in c.nodes if sources is None else sources:
        if u<x.n or not c.f[u].any(): continue
        cand=[] if only_fixed else c.free if allow is None else [v for v in allow if v in c.free]
        local_choices,d=local(c,u,cand)
        choices=[b if b.delta>a.delta+EPS else a for a,b in zip(choices,local_choices)]
        diags.append(d)
    if choices[1].delta<=choices[0].delta+EPS: choices[1]=choices[0]
    if choices[2].delta<=choices[1].delta+EPS: choices[2]=choices[1]
    zz=[apply(z,c,m) for m in choices]
    for m,p in zip(choices,zz):
        assert abs(Context(x,p).whole-c.whole-m.delta)<1e-10, m
    return choices,zz,diags

def digest(text):
    return hashlib.sha256(text).hexdigest()

def toy(joint):
    n,m,k=5,50,5
    p=[(3600,7600),(3100,4200 if joint else 4700),(8000,5500),(4500,6500),(6500,2400),
       (1000,5000),(2000,5500),(4500,3000),(5000,7300)]
    p.extend((300+430*(i%9),200+350*(i//9)) for i in range(n+m-len(p)))
    types=['.9000 .5500 .9000 .1000 .1000','.8800 .1300 .7000 .5000 .5000',
           '.5000 .5000 .5000 .9000 .1000','.9000 .5000 .1000 .5000 .5000',
           '.5000 .5000 .5000 .5000 .5000']
    text=(f'{n} {m} {k}\n'+'\n'.join(f'{a} {b}' for a,b in p)+'\n'+'\n'.join(types)+'\n').encode()
    x=instance(text)
    z=Plan(tuple(range(n)),5,(None,)*n+((0,6,7),(1,0,1),(2,3,4))+(None,)*(m-3))
    return x,z

def intersect(xy,a,b,c,d):
    if len({a,b,c,d})<4:return False
    a,b,c,d=map(tuple,xy[[a,b,c,d]].tolist())
    def cross(p,q,r):return (q[0]-p[0])*(r[1]-p[1])-(q[1]-p[1])*(r[0]-p[0])
    return (all(max(min(a[i],b[i]),min(c[i],d[i]))<=min(max(a[i],b[i]),max(c[i],d[i])) for i in range(2))
            and cross(a,b,c)*cross(a,b,d)<=0 and cross(c,d,a)*cross(c,d,b)<=0)

def verify_branches(x,z,m):
    c=Context(x,z)
    if m.u<0 or m.s==m.u:return None
    old=k,a,b=z.g[m.u]
    kept=[(u,v) for u,v in c.edges if m.u not in (u,v)]
    def blocking(src,t):
        return sorted({tuple(sorted((u,v))) for u,v in kept if intersect(x.xy,src,t,u,v)})
    ans={'old_site_new_outlets':[blocking(m.u,t) for t in (m.a,m.b)],
         'new_site_old_outlets':[blocking(m.s,t) for t in (a,b)],
         'new_site_incoming':[blocking(m.s,p) for p in sorted(set(c.par[m.u]))],
         'new_site_new_outlets':[blocking(m.s,t) for t in (m.a,m.b)],
         'indegree':len(c.par[m.u])}
    assert not any(ans['new_site_incoming']) and not any(ans['new_site_new_outlets'])
    assert (not any(ans['new_site_old_outlets'])) == m.neutral
    return ans

def do_case(x,z,checked,allow=None,sources=None,do2=False):
    moves,sols,loc=search(x,z,sources,allow)
    if do2:
        m2,z2,_=search(x,sols[0],only_fixed=True)
        moves.append(m2[0]);sols.append(z2[0])
    raw=[serialize(a,x.n) for a in [z,*sols]]
    scored=[checked(x.text.splitlines(),b) for b in raw]
    return dict(absolutes=[v[0] for v in scored],reachable=[v[1] for v in scored],
               slots=[sum(r is not None for r in zz.g) for zz in [z,*sols]],
               moves=[m.__dict__ for m in moves],loc=loc,output_sha=[digest(z) for z in raw],
               crossed=[verify_branches(x,z,m) for m in moves[:3]]),raw

def run(root,out=None,toy_only=False,selected=None,detailed=False,self_test=False):
    checked=runpy.run_path(str(root/'stage/independent.py'))['replay']
    if self_test:
        print(json.dumps(unit(checked)),flush=True);return
    if out is not None: out.mkdir(parents=True,exist_ok=True)
    for key in ['toy_neutral','toy_joint']:
        if selected and key not in selected: continue
        x,z=toy(key=='toy_joint')
        d,raw=do_case(x,z,checked,allow=[8],sources=[6])
        d.update(key=key,n=x.n,m=x.m,k=x.k,input_sha=digest(x.text),source='constructed')
        if d['absolutes'][-1]>=d['absolutes'][1]:raise AssertionError(d)
        if (d['absolutes'][-1]<d['absolutes'][2])!=(key=='toy_joint'):raise AssertionError(d)
        print(json.dumps(d),flush=True)
        if out is not None:
            (out/(key+'.in')).write_bytes(x.text)
            for a,b in zip(['old','fixed','neutral','joint'],raw): (out/(key+'.'+a+'.out')).write_bytes(b)
    if toy_only:return
    for grp,count in [('natural',12),('large-nat',6)]:
        for i in range(count):
            key=f'{grp}.{i:04d}'
            if selected and key not in selected:continue
            inp=root/f'run/{grp}/in/{i:04d}.txt'
            old=root/f'run/mature18/{key}.exact.out'
            x=instance(inp.read_bytes());z=parse_plan(old.read_bytes(),x.n,x.m)
            d,raw=do_case(x,z,checked,do2=True)
            assert raw[0]==old.read_bytes()
            d.update(key=key,n=x.n,m=x.m,k=x.k,input_sha=digest(x.text),
                     source=str(old.relative_to(root)),input=str(inp.relative_to(root)))
            d['source_count']=len(d['loc'])
            d['loc_summary']={a:sum(q[a] for q in d['loc']) for a in d['loc'][0] if a not in ('u','best_delta')}
            if not detailed:del d['loc']
            print(json.dumps(d),flush=True)
            if out is not None:
                for a,b in zip(['old','fixed','neutral','joint','fixed2'],raw): (out/(key+'.'+a+'.out')).write_bytes(b)

def unit(checked):
    from itertools import product
    import random
    rng=random.Random(510623)
    visibility=0; legal=0; full=0; trials=0
    # Standalone integer all-four-endpoint check, including incidental collinear segments.
    for _ in range(420):
        xy=np.array(rng.sample(list(product(range(8),repeat=2)),10),dtype=np.int64)
        es=[tuple(rng.sample(range(10),2)) for _ in range(7)]
        w=Visibility(xy,es)
        for a in range(10):
            new=w.visible(np.arange(10),a)
            for b in range(10):
                old=a!=b and not any(intersect(xy,a,b,c,d) for c,d in es)
                assert bool(new[b]) == old
                visibility+=1

    def independent_add(old,u,s,t,a,b):
        g=list(old.g);rt=s if old.root==u else old.root
        g[u]=None
        for j,line in enumerate(g):
            if line is not None and u in line[1:]:
                tt,l,r=line;g[j]=(tt,(s if l==u else l),(s if r==u else r))
        g[s]=(t,a,b)
        return Plan(old.ident,rt,tuple(g))
    for kind in range(6):
        x,z=toy(bool(kind%2))
        u=5 if kind==5 else 6
        g=list(z.g)
        if kind==2:g[7]=(2,6,3)  # two distinct incoming sources, keeps the fence
        if kind==3:g[5]=(0,6,6)  # duplicate outgoing reference, same incoming source twice
        z=Plan(z.ident,z.root,tuple(g))
        candidate_nodes=[i for i,v in enumerate(g) if i<x.n or v is not None]
        nloc=[u,8,9] if kind%2 else [u,8,10]
        checked(x.text.splitlines(),serialize(z,x.n))
        arms=[]
        for s in nloc:
            o=g[u]
            try: checked(x.text.splitlines(),serialize(independent_add(z,u,s,*o),x.n));neutral=True
            except AssertionError:neutral=False
            for a,b in product((t for t in candidate_nodes if t!=u), repeat=2):
                sol=independent_add(z,u,s,0,a,b)
                trials+=1
                try:checked(x.text.splitlines(),serialize(sol,x.n))
                except AssertionError:continue
                arms.append((s,a,b,neutral))
                legal+=1
        tx=x.text.splitlines()
        c=x.n+x.m+1
        for j in range(9):
            if j==0: x=instance(b'\n'.join(tx)+b'\n')
            else:
                pr=[' '.join(f'{rng.randrange(1000,9001)/10000:.4f}' for _ in range(x.n)).encode() for _ in range(x.k)]
                x=instance(b'\n'.join(tx[:c]+pr)+b'\n')
            choices,zz,_=search(x,z,[u],nloc[1:])
            base=checked(x.text.splitlines(),serialize(z,x.n))[0]
            want=[base]*3
            for s,a,b,ne in arms:
                for t in range(x.k):
                    sol=independent_add(z,u,s,t,a,b)
                    val=checked(x.text.splitlines(),serialize(sol,x.n))[0]
                    full+=1
                    if s==u:want[0]=min(want[0],val)
                    if ne:want[1]=min(want[1],val)
                    want[2]=min(want[2],val)
            got=[checked(x.text.splitlines(),serialize(zz1,x.n))[0] for zz1 in zz]
            assert want==got,(kind,j,want,got)
    return dict(unit='all-site/all-target all-K triple',tests=54,
                integer_segment_decisions=visibility,topology_candidates=trials,
                legal_topology_candidates=legal,score_replays=full)

if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('source_root',type=Path)
    p.add_argument('--out',type=Path)
    p.add_argument('--toy-only',action='store_true')
    p.add_argument('--cases',nargs='*')
    p.add_argument('--detailed',action='store_true')
    p.add_argument('--self-test',action='store_true')
    a=p.parse_args()
    run(a.source_root,a.out,a.toy_only,a.cases,a.detailed,a.self_test)
