#!/usr/bin/env python3
"""Static capacity and matched same-tape AHC048 rail renderer; no official cases."""
import argparse
import hashlib
import itertools
import json
from collections import Counter
from dataclasses import dataclass
from reusable_wells48 import COLOR, Fixture, edge, painted, zeros

N=20
K=len(COLOR)
Q=4
TOY=({0:3,1:1},{0:2,2:2},{0:3,1:1},{1:2,2:2},{3:2,4:2},{3:2,4:2})

@dataclass(frozen=True)
class Req:
    pure: int
    mixed: tuple
    @classmethod
    def dose(cls, raw, k):
        return cls(-1,tuple(raw.get(c,0) for c in range(k)))
    @classmethod
    def raw(cls, k):
        return cls(k,())

def plan(q,k,tape):
    r=[0]*k
    qty=[0]*k
    fill=[0]*k
    cap=[0]*k
    starts=[]
    maxlive=0
    C=F=direct=0
    for t,x in enumerate(tape):
        before=r[:]
        on=sum(v>0 for v in r)
        if x.pure>=0:
            assert x.pure<k and not x.mixed
            new=[]
            direct+=1
        else:
            assert len(x.mixed)==k and sum(x.mixed)==q and min(x.mixed)>=0
            new=[c for c,v in enumerate(x.mixed) if v>r[c]]
            for c,v in enumerate(x.mixed):
                fill[c]+=c in new
                concurrent=int(r[c]>0)+int(c in new)
                cap[c]=max(cap[c],concurrent)
                C+=bool(v)+int(v>r[c]>0)
                if v:
                    rem=r[c]+q*int(c in new)-v
                    assert 0<=rem<q
                    d0=qty[c]//q;qty[c]+=v;d1=qty[c]//q
                    assert d1-d0 in (0,1)
                    F+=d1-d0
                    r[c]=rem
        after=sum(v>0 for v in r)
        peak=on+len(new)
        maxlive=max(maxlive,peak)
        starts.append(dict(t=t,remaining_before=before,remaining_after=r[:],live=on,
                           new=new,peak=peak,ongoing=after))
    m=sum(x.pure<0 for x in tape)
    assert fill==[(v+q-1)//q for v in qty] and F==sum(v//q for v in qty)
    V=sum(fill)
    assert sum(r)==q*(V-m)
    assert sum(fill)==F+sum(x>0 for x in r)
    return dict(peak=maxlive,starts=starts,used_colors=sum(c>0 for c in cap),Dmin=sum(cap),
                cap_by_color=cap,mixed=m,direct=direct,V_mix=V,V=V+direct,chunks=C,
                full_lots=F,rem_units=sum(r),fills_by_color=fill)

def path_cap(height,q,w):
    return 0 if not w else height//((q+w-1)//w)

def geometry_one(n,q):
    best=(-1,None)
    for spine in range(n):
        c=path_cap(n,q,spine)+path_cap(n,q,n-1-spine)
        if c>best[0]:best=c,spine
    max_cap,spine=best
    collector=[(r,spine) for r in range(n)]
    paths=[]
    for side,w in [(-1,spine),(1,n-1-spine)]:
        if w==0:continue
        h=(q+w-1)//w
        for r in range(0,n-h+1,h):
            a=[]
            for i in range(q):
                y,x=divmod(i,w)
                a.append((r+y,spine+side*(1+((w-1-x) if y%2 else x))))
            assert len(a)==len(set(a))==q
            assert all(edge(v,w) for v,w in zip(a,a[1:]))
            paths.append(a)
    assert len(paths)==max_cap
    claimed=[x for p in paths for x in p]
    assert len(claimed)==len(set(claimed)) and not set(claimed)&set(collector)
    for p in paths:assert edge(collector[p[0][0]],p[0])
    return collector,paths

def separate_reserve(summary,mode):
    used=[i for i,x in enumerate(summary['cap_by_color']) if x]
    if mode=='pool-min':return [None]*summary['peak']
    if mode=='ded-min':
        return [i for i in used for _ in range(summary['cap_by_color'][i])]
    if mode=='ded-2':
        return [i for i in used for _ in range(2)]
    if mode=='pool-equal':
        return [None]*summary['Dmin']
    raise AssertionError(mode)

def predicted(q,H,s,assignments):
    # Every dry virgin slot can be used immediately without detach.
    nslots=Counter(assignments)
    if None in nslots:
        R=max(0,s['V_mix']-len(assignments))
    else:
        R=sum(max(0,n-nslots[k]) for k,n in enumerate(s['fills_by_color']))
    return dict(reuse_detaches=R,opens=s['chunks'],cuts=s['chunks']-s['full_lots'],
                O=H+s['V']+R+2*s['chunks']-s['full_lots'])

def min_pool_for_budget(H,s,T):
    op0=H+s['V']+2*s['chunks']-s['full_lots']
    if T<op0:return None # even with unlimited virgin channels
    return max(s['peak'],s['V_mix']-(T-op0))

def draw(q,k,tape,mode):
    assert k==K
    s=plan(q,k,tape);chosen=separate_reserve(s,mode);pred=predicted(q,len(tape),s,chosen)
    collector,allpaths=geometry_one(N,q)
    assert len(chosen)<=len(allpaths)
    L=allpaths[:len(chosen)]
    f=Fixture(q,collector[0]);f.open.update(edge(a,b) for a,b in zip(collector,collector[1:]))
    for path in L:f.open.update(edge(a,b) for a,b in zip(path,path[1:]))
    pos=[0]*len(L)
    assigned=[None]*len(L)
    refill=[False]*len(L)
    leaves={}
    for t,x in enumerate(tape):
        assert sorted(leaves)==[c for c,v in enumerate(s['starts'][t]['remaining_before']) if v>0]
        if x.pure>=0:
            f.add(f.collector,x.pure);f.serve({x.pure:q});continue
        pending={}
        busy=set(leaves.values())
        names=s['starts'][t]['new']
        for c in names:
            ok=[j for j in range(len(L)) if j not in busy and chosen[j] in (c,None)]
            a=min(ok,key=lambda j:(refill[j],j))
            if refill[a]:
                assert pos[a]==q
                f.wall(collector[L[a][0][0]],L[a][0])
                f.counters['detach']+=1
            f.guard([(L[a][0],zeros(),q)])
            f.add(L[a][0],c)
            f.guard([(L[a][0],painted(c,q),q)])
            refill[a]=True;pos[a]=0;assigned[a]=c
            pending[c]=a;busy.add(a)
        assert len(busy)==s['starts'][t]['peak']
        current=[0]*k
        releases=[]
        for c,v in enumerate(x.mixed):
            left=v
            while left:
                if c not in leaves:leaves[c]=pending.pop(c)
                a=leaves[c]
                path=L[a]
                assert assigned[a]==c
                start=pos[a]
                u=min(q-start,left)
                end=start+u;assert u>0
                if end<q:
                    f.wall(path[end-1],path[end]);f.counters['cut']+=1
                entry=path[start-1] if start else collector[path[0][0]]
                f.wall(entry,path[start]);f.counters['open']+=1
                pos[a]=end
                current[c]+=u;left-=u
                f.guard([(f.collector,tuple(current),None)])
                if end==q:
                    del leaves[c]
                    releases.append(a)
        assert not pending and current==list(x.mixed)
        assert len(leaves)==s['starts'][t]['ongoing']
        # None of releases participates in assignment until the next t.
        f.serve({c:v for c,v in enumerate(x.mixed) if v})
        f.guard([(f.collector,zeros(),None)])
    rr=f.check();assert rr['ops']==pred['O']
    assert rr['V']==s['V'] and rr['end_units']==s['rem_units']
    assert f.counters['detach']==pred['reuse_detaches']
    assert f.counters['open']==pred['opens'] and f.counters['cut']==pred['cuts']
    for txt,kind in zip(f.text(),('input','output')):
        rr[kind+'_sha256']=hashlib.sha256(txt.encode()).hexdigest()
    return {'renderer':mode,'reserved_slots':len(chosen),'reserved_area':N+q*len(chosen),
            'common_layout_limit':len(allpaths),**pred,**rr},f

def static_geometry_table():
    worst=20*20-20
    rows=[]
    for q in (6,8,9,10,12,15,19,24,30,38,48):
        g,paths=geometry_one(N,q)
        rows.append(dict(q=q,lane_capacity_one_spine=len(paths),spine=g[0][1],
                         area_limit=worst//q,max_palette_full_ded2=len(paths)//2))
    return rows

def public_control():
    q=Q;k=K
    tape=[Req.dose(r,k) for r in TOY]
    geometry=static_geometry_table()
    cap=plan(q,k,tape)
    assert cap['peak']==4 and cap['Dmin']==6
    assert cap['starts'][1]['peak']==4 and cap['starts'][1]['ongoing']==3
    same={m:draw(q,k,tape,m)[0] for m in ('ded-2','ded-min','pool-equal','pool-min')}
    assert len({q['input_sha256'] for q in same.values()})==1
    assert [(v['reserved_slots'],v['O'],v['V'],v['E']) for v in same.values()]==[
        (10,32,6,0.),(6,32,6,0.),(6,32,6,0.),(4,34,6,0.)]
    # Closed intervals with t_free == t_fill must overlap; the terminal residue
    # and direct intervals are accounted for without compiling a new solver.
    plain=plan(q,k,[Req.dose({0:1,1:3},k),Req.raw(5),Req.dose({0:2,1:2},k)])
    assert plain['Dmin']==plain['peak']==3 and plain['direct']==1
    assert plain['starts'][1]['new']==[] and plain['starts'][1]['peak']==2
    assert plain['rem_units']==4 and plain['V']-3==1
    budget={T:min_pool_for_budget(len(tape),cap,T) for T in (31,32,33,34,35)}
    assert list(budget.values())==[None,6,5,4,4]
    return dict(matched=same,peak_examples=cap,spine_capacity=geometry,
                min_pool_for_T=budget,equal_capacity_with_pure_and_terminal_residual=plain)

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--emit',choices=('ded-2','ded-min','pool-equal','pool-min'))
    parser.add_argument('--kind',choices=('input','output'),default='output')
    a=parser.parse_args()
    if a.emit:
        _,f=draw(Q,K,[Req.dose(r,K) for r in TOY],a.emit)
        print(f.text()[a.kind=='output'],end='')
    else:print(json.dumps(public_control(),indent=2,ensure_ascii=False))
