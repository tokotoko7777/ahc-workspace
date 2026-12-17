#!/usr/bin/env python3
"""Fixed catalogue: oracle removal of one unrelated belt support, then neutral re-embedding."""
import argparse
import json
from pathlib import Path
import runpy
import numpy as np
from relocation51 import (Context, Move, Plan, Visibility, apply, digest, instance,
                          intersect, parse_plan, serialize, toy)
EPS=1e-11

def crossings(xy,s,ts,G):
    """Columns are existing unoriented segments; rows are proposed s→ts."""
    a,b=G.T
    A=xy[a][:,None,:];B=xy[b][:,None,:]
    T=xy[ts][None,:,:];S=xy[s]
    def cp(X,Y):return X[...,0]*Y[...,1]-X[...,1]*Y[...,0]
    out=(np.all(np.maximum(S,T)>=np.minimum(A,B),axis=2)&
         np.all(np.minimum(S,T)<=np.maximum(A,B),axis=2))
    out&=((a!=s)&(b!=s))[:,None]&((a[:,None]!=ts)&(b[:,None]!=ts))
    return (out & (cp(B-A,S-A)*cp(B-A,T-A)<=0)
           & (cp(T-S,A-S)*cp(T-S,B-S)<=0)).T

def optimal(A,B,t,can):
    j=np.flatnonzero(can)
    if len(j)==0:return None
    L=A[:,j];R=B[:,j]
    a=L.argmax(1);b=R.argmax(1);q=np.arange(len(A))
    values=L[q,a]+R[q,b]
    k=int(values.argmax())
    return float(values[k]),k,int(t[j[a[k]]]),int(t[j[b[k]]])

def solve(x,z,check,sources=None,allowed_new=None,allowed_reloc=None):
    c=Context(x,z)
    if sources is None:
        order=sorted(((-float(c.f[u].sum()),u) for u in c.nodes if u>=x.n and c.f[u].any()))
        sources=[u for _,u in order[:12]]
    allowed_new=c.free if allowed_new is None else allowed_new
    allowed_reloc=c.free if allowed_reloc is None else allowed_reloc
    best0=(0.,None);bestup=(0.,None)
    choices=[]
    count=dict(sources=len(sources),attempted=(0),with_sites=0,insert_sites=0,segments=0,unblocked=0,
               blocked_single=0,blocked_multi=0,owner_groups=0,owner_better_local=0,
               owner_above_best_fixed=0,relocation_sites=0,relocation_fit=0,nonlocal_cuts=0)
    for v in sources:
        vt,a,b=z.g[v]
        ban=c.ancestors(v)
        ts=np.array([j for j in c.nodes if j not in ban],dtype=np.int64)
        exclude={v,a,b,*c.par[v]}
        ownership=set(w for w in c.nodes if w>=x.n and w not in exclude and c.f[w].any())
        for which,out in enumerate((a,b)):
            count['attempted']+=1
            family=c.edges.copy()
            family.remove((v,out))
            G=np.array(sorted({tuple(sorted(e)) for e in family}),dtype=np.int64)
            visible=Visibility(x.xy,family)
            ss=np.array(allowed_new,dtype=np.int64)
            if not len(ss):continue
            ss=ss[visible.visible(ss,v)]
            if not len(ss):continue
            count['with_sites']+=1
            gap=np.linalg.norm(x.xy[ss]-x.xy[v],axis=1)+np.linalg.norm(x.xy[ss]-x.xy[out],axis=1)
            ss=ss[np.lexsort((ss,gap))[:4]]
            f=c.f[v]*(x.p[vt] if which==0 else 1-x.p[vt])
            A=(x.p*f)@c.v[ts].T
            B=((1-x.p)*f)@c.v[ts].T
            base=float(f@c.v[out])
            for new in ss:
                new=int(new)
                count['insert_sites']+=1
                H=crossings(x.xy,new,ts,G)
                direct=~H.any(1)
                count['segments']+=len(ts); count['unblocked']+=int(direct.sum())
                fixed=optimal(A,B,ts,direct)
                if fixed and fixed[0]-base>best0[0]+EPS:
                    best0=(fixed[0]-base,(v,which,new,*fixed[1:]))
                groups={}
                for j in np.flatnonzero(~direct):
                    ids=np.flatnonzero(H[j]); own=set(G[ids[0]])
                    for e in ids[1:]:
                        own.intersection_update(G[e])
                        if not own:break
                    own.intersection_update(ownership)
                    if own:
                        count['blocked_single']+=1
                        for w in sorted(own):groups.setdefault(int(w),[]).append(j)
                    else: count['blocked_multi']+=1
                for w,indices in groups.items():
                    count['owner_groups']+=1
                    mask=direct.copy();mask[indices]=True;mask[ts==w]=False
                    oracle=optimal(A,B,ts,mask)
                    if oracle is None or oracle[0]<= (fixed[0] if fixed else -np.inf)+EPS:continue
                    count['owner_better_local']+=1
                    g=oracle[0]-base
                    desc=(v,which,new,*oracle[1:],w)
                    if g>bestup[0]+EPS:bestup=(g,desc)
                    choices.append((g,desc))
    # Geometric oracle: don't emit or score graph with missing incident edges.
    # The optional physical arm only attempts the top logical outlet pair per tuple.
    bestfit=(best0[0],None)
    ue=[];fe=[]
    for g,choice in sorted(choices,key=lambda q:(-q[0],q[1])):
        if g<=best0[0]+EPS:break
        count['owner_above_best_fixed']+=1
        v,which,new,k,a,b,w=choice
        rw=np.array([t for t in allowed_reloc if t!=new],dtype=np.int64)
        if not len(rw):continue
        # Require w to be independently movable BEFORE adding the branch.
        incident=[(e,t) for e,t in c.edges if w in (e,t)]
        neighbors=sorted({t if e==w else e for e,t in incident})
        family=[(e,t) for e,t in c.edges if w not in (e,t)]
        fixed_vis=Visibility(x.xy,family)
        for t in neighbors:
            rw=rw[fixed_vis.visible(rw,t)]
        count['relocation_sites']+=len(rw)
        ue.append((g,choice,len(rw)))
        ext=Visibility(x.xy,[(v,new),(new,a),(new,b)])
        for t in neighbors:
            rw=rw[ext.visible(rw,t)]
        count['relocation_fit']+=len(rw)
        if not len(rw):continue
        count['nonlocal_cuts']+=1
        if g>bestfit[0]+EPS:bestfit=(g,(*choice,int(rw[0])))
        fe.append((g,choice,len(rw)))
    if bestup[0]<best0[0]+EPS:bestup=(best0[0],None)

    def materialize(choice,moving):
        if choice is None:return z
        v,j,s,k,a,b=choice[:6]
        work=z
        if moving:
            w,r=choice[-2:]
            t,f,g=z.g[w]
            work=apply(z,c,Move(0.,w,r,t,f,g))
            assert work.g[v]==z.g[v]
        G=list(work.g)
        t,f,g=G[v]
        G[v]=(t,f,s) if j else (t,s,g)
        G[s]=(k,a,b)
        return Plan(work.ident,work.root,tuple(G))

    ordinary=materialize(best0[1],False)
    actual=materialize(bestfit[1],True) if bestfit[1] is not None else ordinary
    expect=[c.whole,c.whole+best0[0],c.whole+bestfit[0]]
    assert all(abs(Context(x,p).whole-y)<1e-10 for p,y in zip([z,ordinary,actual],expect))
    raw=[serialize(p,x.n) for p in [z,ordinary,actual]]
    checks=[check(x.text.splitlines(),b) for b in raw]
    result=dict(absolute=[v[0] for v in checks],reachable=[v[1] for v in checks],
                old_best=best0,new_upper=bestup,new_actual=bestfit,
                gain_oracle_over_fixed=(bestup[0]-best0[0])/x.n*1e9,
                feasible=[(g,ch,l) for g,ch,l in fe],attempt=ue,count=count,
                output_sha=[digest(b) for b in raw],input_sha=digest(x.text))
    return result,raw

def unit():
    from itertools import product
    from random import Random
    rng=Random(516203)
    checked=owners=0
    for _ in range(150):
        xy=np.array(rng.sample(list(product(range(8),repeat=2)),10),dtype=np.int64)
        es=np.array([tuple(rng.sample(range(10),2)) for _ in range(8)],dtype=np.int64)
        for s in range(10):
            ts=np.array([t for t in range(10) if t!=s],dtype=np.int64)
            B=crossings(xy,s,ts,es)
            for j,t in enumerate(ts):
                w=[e for e,(a,b) in enumerate(es) if intersect(xy,s,int(t),int(a),int(b))]
                assert np.flatnonzero(B[j]).tolist()==w
                checked+=len(es)
                possible=set(range(10))
                for z in w:possible.intersection_update(es[z])
                assert possible=={u for u in range(10) if all(u in es[z] for z in w)}
                owners+=10
    return dict(integer_checks=checked,owner_tests=owners)

def run(root,out,toy_only):
    chk=runpy.run_path(str(root/'stage/independent.py'))['replay']
    if out:out.mkdir(parents=True,exist_ok=True)
    x,z=toy(False)
    b=x.text.splitlines()
    b[1:11]=[b'3200 4400',b'3500 4550',b'9000 4200',b'6000 7000',b'7900 7350',
             b'1000 5000',b'3000 5000',b'6000 2800',b'4000 4200',b'4500 5650']
    # 8 is the added branch; 9 is the unrelated w neutral site.
    x=instance(b'\n'.join(b)+b'\n')
    r,raw=solve(x,z,chk,sources=[6],allowed_new=[8],allowed_reloc=[9])
    r['key']='toy'
    assert r['absolute'][2]<r['absolute'][1] and abs(r['new_actual'][0]-r['new_upper'][0])<EPS
    print(json.dumps(r),flush=True)
    if out:
        (out/'toy.in').write_bytes(x.text)
        for n,y in zip(('orig','graft','new'),raw):(out/('toy.'+n+'.out')).write_bytes(y)
    if toy_only:return
    for group,num in [('natural',12),('large-nat',6)]:
        for i in range(num):
            key=f'{group}.{i:04d}'
            inp=root/f'run/{group}/in/{i:04d}.txt'
            arm=root/f'run/mature18/{key}.exact.out'
            x=instance(inp.read_bytes());z=parse_plan(arm.read_bytes(),x.n,x.m)
            r,raw=solve(x,z,chk);r['key']=key;r['input']=str(inp.relative_to(root))
            print(json.dumps(r),flush=True)
            if out:
                for n,y in zip(('orig','graft','new'),raw):(out/(key+'.'+n+'.out')).write_bytes(y)

if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('source_root',type=Path)
    p.add_argument('--out',type=Path)
    p.add_argument('--toy-only',action='store_true')
    p.add_argument('--self-test',action='store_true')
    a=p.parse_args()
    if a.self_test:print(json.dumps(unit()))
    else:run(a.source_root,a.out,a.toy_only)
