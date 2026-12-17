"""Preserve M tape batches and P direct orders with the frozen renderer."""
from bisect import bisect_right
from collections import defaultdict
from dataclasses import dataclass
from renderer import Q,N,plan,render,emit
def parse_tape(data,meta):
    N,K,H,T,D=meta; raw=data.splitlines()
    assert len(raw)==1+H and list(map(int,raw[0].split()))==[Q,K,H,T,D]
    w=[];mixed=[];when=[];P={}
    for t,row in enumerate(raw[1:]):
        kind,*a=row.split();x=tuple(map(int,a))
        if kind==b'P':
            c,=x;assert 0<=c<K
            l=[0]*K;l[c]=Q;w.append(tuple(l));P[t]=c
        else:
            assert kind==b'M' and len(x)==K and sum(x)==Q and all(0<=y<=Q for y in x)
            assert 1<=sum(y>0 for y in x)<=3
            w.append(x);mixed.append(x);when.append(t)
    return w,mixed,when,P
@dataclass(frozen=True)
class Interval:
    key:tuple
    u:int
    v:int
def full_calendar(mixed,when,L,K,H):
    p=plan(mixed,L,K)
    mandatory=[0]*H
    dropped={(p.gaps[i].key,when[p.gaps[i].u],when[p.gaps[i].v]) for i in p.dropped}
    for t,z in zip(when,p.steps,strict=True):
        mandatory[t]=len(z)
    gaps=[];kept=[];oldcap=mandatory[:];newcap=mandatory[:]
    for key,vs in sorted(p.visits.items()):
        for (a,_),(b,_) in zip(vs,vs[1:]):
            u,v=when[a],when[b]
            if v>u+1:
                gaps.append(Interval(key,u,v));keep=(key,u,v) not in dropped;kept.append(keep)
                for t in range(u+1,v):
                    oldcap[t]+=1
                    newcap[t]+=int(keep)
    assert sum(not x for x in kept)==len(dropped) and max(newcap)<=L
    return p,mandatory,gaps,kept,max(oldcap),max(newcap)

def adapt(mixed,when,P,K,T):
    # Inserting P removes no batch and needs no isolated lane. A P title is
    # injected immediately AFTER the preceding melt's delivery, so collector
    # dry, before cleanup. Stored pure suffixes are all still partitioned off.
    v,h,m,meta=render(mixed,20,K,max_ops=T-2*len(P))
    add=defaultdict(list)
    for t,c in sorted(P.items()):
        after_index=bisect_right(when,t)-1
        add[after_index].append((1,0,0,c));add[after_index].append((2,0,0))
    ops=add[-1][:]
    target=0;indices={}
    for i,k in enumerate(m):
        indices[i]=len(ops);ops.append(k)
        if k[0]==2:
            ops.extend(add[target]);target+=1
    for x in meta['events']:
        for a in ('discard_at','pour_at'):
            if a in x:x[a]=indices[x[a]]
        x['t']=when[x['t']]
    assert target==len(mixed) and len(ops)==meta['predicted_ops']+2*len(P)<=T
    assert sum(x[0]==1 for x in ops)==meta['pours']+len(P)
    return emit(v,h,ops),dict(meta,direct=len(P),whole_H=len(mixed)+len(P),
        total_pours=meta['pours']+len(P),total_ops=len(ops),T=T)
