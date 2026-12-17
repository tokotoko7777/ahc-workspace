#!/usr/bin/env python3
"""Static readback of the 5 previously guaranteed same-q0 pairs only. No solver or evaluator."""
import argparse
from collections import deque
import csv
from hashlib import sha256
from itertools import combinations, permutations
import json
from math import isqrt
from pathlib import Path

PIN="6fe3293e4658a2bb9e630d830668366a57106c7f5062b53adfbdc8f851ef5815"
SLOTS={3:1,4:2,7:1,9:1}

def edge(x,y):return min(x,y),max(x,y)

def shape(g,T):
    if len(T)!=len(g)-1:return False
    pos=set(g)
    if any(a not in pos or b not in pos or a>=b for a,b in T):return False
    if not g:return False
    vv={next(iter(g))}
    while True:
        done=len(vv)
        for a,b in T:
            if a in vv or b in vv:vv.update((a,b))
        if len(vv)==done:return vv==pos

def induced(group,q,E):
    if not group<=q:return None
    p=tuple((a,b) for a,b in E if a in group and b in group)
    return p if shape(group,p) else None

def tree_of(t):
    q=t["query"].split()
    assert q[0]=="?" and int(q[1])==len(q)-2
    g=frozenset(map(int,q[2:]))
    E=tuple(sorted(edge(*map(int,l.split())) for l in t["response"].splitlines()))
    assert shape(g,E)
    return int(t["i"]),g,E

def bounds(box,u,v):
    a,b=box[u],box[v]
    lx=max(0,a[0]-b[1],b[0]-a[1]);ly=max(0,a[2]-b[3],b[2]-a[3])
    ux=max(a[1]-b[0],b[1]-a[0]);uy=max(a[3]-b[2],b[3]-a[2])
    return isqrt(lx*lx+ly*ly),isqrt(ux*ux+uy*uy)

class Ordinal:
    def __init__(self,box,answers,targets):
        self.box=box
        self.adj={a:{} for a in targets}
        for serial,q,T in answers:
            ni={v:[] for v in q}
            for u,v in T:
                ni[u].append(v);ni[v].append(u)
                self.adj.setdefault((u,v),{})
            for u in sorted(q):
                s=[(u,-1,())]
                while s:
                    v,p,path=s.pop()
                    if v>u and len(path)>1:
                        e=(u,v);self.adj.setdefault(e,{})
                        for f in path:
                            step=int(f>e)
                            a=self.adj[f]
                            prev=a.get(e)
                            if prev is None or prev[0]<step:a[e]=(step,serial)
                    for w in ni[v]:
                        if w!=p:s.append((w,v,path+(edge(v,w),)))
        deg={v:0 for v in self.adj}
        for nxt in self.adj.values():
            for v in nxt:deg[v]+=1
        ready=deque(sorted(x for x,d in deg.items() if d==0))
        self.order=[]
        while ready:
            u=ready.popleft()
            self.order.append(u)
            for v in self.adj[u]:
                deg[v]-=1
                if deg[v]==0:ready.append(v)
        assert len(self.order)==len(self.adj),"impossible ordinal cycle in static prefix"
        self.lb={};self.ub={}
        for u,v in self.adj:
            self.lb[(u,v)],self.ub[(u,v)]=bounds(box,u,v)
        for e in self.order:
            for f,(d,source) in self.adj[e].items():
                self.lb[f]=max(self.lb[f],self.lb[e]+d)
        for e in self.order[::-1]:
            for f,(d,source) in self.adj[e].items():
                self.ub[e]=min(self.ub[e],self.ub[f]-d)
        assert all(self.lb[e]<=self.ub[e] for e in self.adj)
        self.cache={}
    def longest(self,lo):
        if lo not in self.cache:
            best={lo:0};parent={}
            for z in self.order:
                if z not in best:continue
                for w,(b,serial) in self.adj[z].items():
                    v=best[z]+b
                    if w not in best or v>best[w]:
                        best[w]=v;parent[w]=(z,serial,b)
            self.cache[lo]=(best,parent)
        return self.cache[lo]
    def lower_delta(self,a,b):
        # Lower bound on d(a)-d(b), not an observed length.
        interval=self.lb[a]-self.ub[b]
        best,parents=self.longest(b)
        k=best.get(a,None)
        return dict(lb=max(interval,k) if k is not None else interval,interval=interval,path_delta=k)
    def witness(self,a,b):
        p=self.lower_delta(a,b)
        steps=[]
        if p["path_delta"] is not None and p["path_delta"]>=p["interval"]:
            v=a;parent=self.longest(b)[1]
            while v!=b:
                u,serial,d=parent[v];steps.append(dict(smaller=u,larger=v,serial=serial,integer_delta=d));v=u
            steps.reverse()
        p["bound_path"]=steps
        return p
    def matching_lower(self,a,b):
        assert len(a)==len(b)
        if not a:return 0,[]
        w={(u,v):self.lower_delta(u,v)["lb"] for u in a for v in b}
        options=[]
        for pp in permutations(b):
            options.append((sum(w[x,y] for x,y in zip(a,pp)),pp))
        value,order=min(options,key=lambda z:(-z[0],z[1]))
        return value,[dict(removed=u,added=v,**self.witness(u,v)) for u,v in zip(a,order)]

def assigned_final(raw,sizes):
    by=raw.splitlines()
    at=by.index(b"!")+1
    allrows=[]
    for k in sizes:
        g=frozenset(map(int,by[at].split()))
        assert len(g)==k
        allrows.append(g);at+=k
    assert at==len(by)
    return allrows

def audit(path):
    assert sha256((path/"SHA256SUMS").read_bytes()).hexdigest()==PIN
    allrecords=csv.DictReader((path/"evidence/observer/CASE_ROWS.csv").open())
    traced={}
    for r in allrecords:
        slot=int(r["panel_slot"])
        if slot in SLOTS:traced[slot]=r
    assert set(traced)==set(SLOTS)
    report=[]
    for slot,nalts in sorted(SLOTS.items()):
        r=traced[slot]
        assert int(r["q0_only_pairs_guaranteed"])==nalts
        name=r["file"];stem=Path(name).stem
        o=path/"evidence/observer"/stem
        ref=path/"evidence/reference"/stem
        metrics=json.loads((o/"stderr.raw").read_text().split("AHC045OBS ",1)[1])
        assert metrics["b"]==1
        event=[json.loads(v) for v in (ref/"tape.jsonl").read_text().splitlines()]
        cut=int(r["q0_serial"]);seam=int(r["old_u"])
        assert cut>seam and event[cut-1]["i"]==cut
        full=tuple(metrics["local_cities"]); U=frozenset(full)
        gid=int(metrics["q0_group"])
        other=metrics["group_a"] if metrics["group_a"]!=gid else metrics["group_b"]
        G=frozenset(v for i,v in enumerate(full) if metrics["q0_mask"]>>i&1)
        (s,)=U-G
        _,q0,T=tree_of(event[cut-1])
        assert q0==G
        past=tuple(tree_of(t) for t in event[:seam])
        assert not any(induced(G,q,E) is not None for _,q,E in past)
        candidates=[]
        for x in sorted(G):
            H=(G-{x})|{s}
            witnesses=[]
            for qi,q,E in past:
                W=induced(H,q,E)
                if W is not None:witnesses.append((qi,W,U<=q))
            if not witnesses:continue
            W=witnesses[0][1]
            assert all(w==W for _,w,_ in witnesses)
            candidates.append((x,H,W,witnesses))
        assert len(candidates)==nalts
        lines=(path/"public"/name).read_text().splitlines()
        N,M,Q,L,Width=map(int,lines[0].split());sizes=list(map(int,lines[1].split()))
        boxes=[tuple(map(int,x.split())) for x in lines[2:]]
        assert len(lines)==len(boxes)+2==N+2 and sizes[gid]==len(G) and sizes[other]==1
        final=assigned_final((ref/"stdout.raw").read_bytes(),sizes)
        declared_queries=[frozenset(map(int,z["query"].split()[2:])) for z in event]
        allprefix=tuple(tree_of(t) for t in event[:cut])
        targets=set(T)
        for x,H,W,_ in candidates:
            targets.update(W)
            for y,z in T:
                if y==x:targets.add(edge(s,z))
                if z==x:targets.add(edge(s,y))
        ords=Ordinal(boxes,allprefix,targets)
        for x,H,W,witnesses in candidates:
            removed=tuple(sorted(set(T)-set(W)));added=tuple(sorted(set(W)-set(T)))
            n=len(added)
            assert 1<=n==len(removed)
            old_edges_x=[e for e in T if x in e]
            degree=len(old_edges_x)
            assert degree>=1
            naiveL=sum(bounds(boxes,*u)[0] for u in removed)-sum(bounds(boxes,*v)[1] for v in added)
            naiveU=sum(bounds(boxes,*u)[1] for u in removed)-sum(bounds(boxes,*v)[0] for v in added)
            diff,proof=ords.matching_lower(removed,added)
            opp,upper_proof=ords.matching_lower(added,removed)
            assert naiveL<=diff<=-opp<=naiveU
            leaf_replacement=None
            if degree==1:
                old=old_edges_x[0]
                y=next(i for i in old if i!=x)
                incoming=edge(s,y)
                one=ords.witness(old,incoming)
                leaf_replacement=dict(anchor=y,incoming=incoming,old_edge=old,bound=one,
                   tree_is_old_constructive_replacement=(set(W)==(set(T)-{old})|{incoming}))
            final_tag="same_old" if final[gid]==G and final[other]=={s} else (
                "same_candidate" if final[gid]==H and final[other]=={x} else "different_final")
            report.append(dict(slot=slot,q0=cut,old_group=sorted(G),old_gid=gid,singleton_gid=other,
                old_singleton=s,leave=x,leave_degree_q0=degree,new_group=sorted(H),
                witness_serials=[i for i,_,_ in witnesses],
                any_witness_includes_whole_pair=any(v for _,_,v in witnesses),oldMST=T,alternateMST=W,
                removed=removed,added=added,naive_bounds=[naiveL,naiveU],difference_bounds=[diff,-opp],
                lower_proof=proof,upper_proof=upper_proof,legacy_leaf_opportunity=leaf_replacement,
                old_final=final_tag,old_final_groups=(sorted(final[gid]),sorted(final[other])),
                later_query_same_alternative=[i+1 for i,z in enumerate(declared_queries) if i+1>cut and z==H],
                prefix_answers=len(allprefix),ordinal_nodes=len(ords.adj),
                ordinal_links=sum(map(len,ords.adj.values()))))
    assert len(report)==5
    return report

def artificial_mst(q,coords):
    g=frozenset(q)
    def d(e):
        u,v=e; x=coords[u][0]-coords[v][0];y=coords[u][1]-coords[v][1]
        return isqrt(x*x+y*y)
    options=[]
    for T in combinations(tuple(sorted(combinations(sorted(g),2))),len(g)-1):
        if shape(g,T):
            options.append((sum(map(d,T)),tuple(sorted((d(e),*e) for e in T)),T))
    a,_,c=min(options)
    return a,c

def toy():
    G=(0,1,2);H=(0,2,3);whole=(0,1,2,3)
    # Improvement missed by leaf-only exchange: the removed city has degree two.
    pos=((0,0),(2,3),(4,0),(2,1))
    broad=[(0,4,0,3)]*4
    v,union=artificial_mst(whole,pos); C,T=artificial_mst(G,pos);D,W=artificial_mst(H,pos)
    assert (v,C,D,union)==(6,6,4,((0,3),(1,3),(2,3)))
    assert induced(frozenset(G),frozenset(whole),union) is None
    assert induced(frozenset(H),frozenset(whole),union)==W
    o=Ordinal(broad,((1,frozenset(whole),union),(2,frozenset(G),T)),set(T)|set(W))
    L,J=o.matching_lower(T,W);U,K=o.matching_lower(W,T)
    assert L>=2 and L<=C-D<=-U
    nonleaf=dict(whole_reply=union,q0_reply=T,alt_tree=W,costs=[C,D],bound=[L,-U],proof=J)
    # Ambiguity under identical transcript even though both MSTs are exactly known as edge IDs.
    worlds=[((0,0),(6,2),(12,0),(6,7)),((0,0),(6,7),(12,0),(6,2))]
    observed=[];amb=[]
    for x in worlds:
        C,T=artificial_mst(G,x);D,W=artificial_mst(H,x)
        observed.append((T,W));amb.append((C,D,C-D))
    assert observed[0]==observed[1] and [r[2] for r in amb]==[-6,6]
    toy_boxes=[(0,0,0,0),(6,6,2,7),(12,12,0,0),(6,6,2,7)]
    t,w=observed[0]
    o=Ordinal(toy_boxes,((1,frozenset(H),w),(2,frozenset(G),t)),set(t)|set(w))
    L,_=o.matching_lower(t,w);U,_=o.matching_lower(w,t)
    assert (L,-U)==(-6,6)
    # Existing leaf mechanism overlaps with this feasible exchange.
    pos=((0,0),(1,0),(4,0),(2,0))
    C,T=artificial_mst(G,pos);D,W=artificial_mst((0,1,3),pos)
    assert C==4 and D==2 and set(W)==(set(T)-{(1,2)})|{(1,3)}
    return dict(nonleaf=nonleaf,ambiguity=dict(replies=observed[0],true_arithmetic=amb,bound=[L,-U]),
        leaf_overlap=dict(q0_reply=T,alt_tree=W,costs=[C,D]))

if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("frozen_natural12_root",type=Path)
    m=p.parse_args()
    print(json.dumps(dict(static_natural_prefix=audit(m.frozen_natural12_root),artificial=toy()),indent=2))
