#!/usr/bin/env python3
"""Only fixed artificial multigraphs. Independent Floyd vs three exact chain aggregations."""
from argparse import ArgumentParser
from bisect import bisect_right
from collections import Counter, defaultdict
from dataclasses import dataclass
from heapq import heappush, heappop
from itertools import combinations
from pathlib import Path
import json

INF=10**30
PENALTY=1_000_000_000
KEYS=("port_port","port_chain","same_chain","different_chain","disconnected")

@dataclass
class Chain:
    a:int
    b:int
    length:int
    places:list
    kind:str
    edge_ids:list

class Day:
    def __init__(self,n,named_edges):
        self.n=n
        links=[[] for _ in range(n)]
        types=Counter()
        for eid,u,v,w in named_edges:
            assert 0<=u<n and 0<=v<n and w>0
            links[u].append((eid,v,w))
            links[v].append((eid,u,w))
        self.cc=[-1]*n
        self.parts=[]
        for initial in range(n):
            if self.cc[initial]!=-1:continue
            stack=[initial]; self.cc[initial]=len(self.parts); part=[]
            while stack:
                u=stack.pop();part.append(u)
                for e,v,w in links[u]:
                    if self.cc[v]!=-1:continue
                    self.cc[v]=self.cc[u];stack.append(v)
            self.parts.append(sorted(part))
        ports=set(u for u,L in enumerate(links) if len(L)!=2)
        pure_anchor=set()
        for p in self.parts:
            if all(len(links[x])==2 for x in p):
                # One artificial port for the entire all-degree-two component;
                # a "cycle" descriptor is strictly distinct from a returning ear.
                pure_anchor.add(p[0]);ports.add(p[0])
        self.ports=sorted(ports)
        self.chains=[]
        self.interior={}
        seen=set()
        for a in self.ports:
            for e,nxt,w in links[a]:
                if e in seen:continue
                seen.add(e); ids=[e]
                at=nxt; x=w; positions=[]
                while at not in ports:
                    assert len(links[at])==2
                    positions.append((x,at))
                    pending=[t for t in links[at] if t[0]!=e]
                    assert len(pending)==1
                    e,at,w=pending[0]
                    assert e not in seen
                    seen.add(e);ids.append(e);x+=w
                u,v=a,at
                kind="pure_cycle" if a in pure_anchor else "returning_ear" if u==v else "ordinary"
                assert (a not in pure_anchor) or at==a
                if u>v:
                    u,v=v,u
                    positions=[(x-l,z) for l,z in reversed(positions)]
                    ids.reverse()
                k=len(self.chains)
                self.chains.append(Chain(u,v,x,positions,kind,ids))
                types[kind]+=1
                for l,z in positions:
                    assert z not in self.interior
                    self.interior[z]=(k,l)
        assert len(seen)==len(named_edges) and len(ports)+len(self.interior)==n
        assert set(seen)=={e for e,_,_,_ in named_edges}
        assert sum(len(t.edge_ids) for t in self.chains)==len(named_edges)
        assert set(self.interior).isdisjoint(ports)
        self.types=types
        minimum={}
        for t in self.chains:
            if t.a!=t.b:
                key=(t.a,t.b)
                minimum[key]=min(minimum.get(key,INF),t.length)
        arcs={u:[] for u in ports}
        for (u,v),w in minimum.items():
            arcs[u].append((v,w));arcs[v].append((u,w))
        self.D={}
        self.relax_slots_core=0
        for root in self.ports:
            d={root:0};pq=[(0,root)]
            while pq:
                x,u=heappop(pq)
                if d[u]!=x:continue
                for v,w in arcs[u]:
                    self.relax_slots_core+=1
                    if x+w<d.get(v,INF):
                        d[v]=x+w;heappush(pq,(x+w,v))
            self.D[root]=d
        self.relax_slots_original=sum(len(p)*sum(len(links[u]) for u in p) for p in self.parts)
        self.shortcut_edges=len(minimum)
        self.nonempty=[(k,p) for k,p in enumerate(self.chains) if p.places]

    def dist(self,u,v):
        if self.cc[u]!=self.cc[v]:return PENALTY
        x=self.interior.get(u);y=self.interior.get(v)
        D=self.D
        if x is None and y is None:return D[u][v]
        if x is None:
            u,v,x,y=v,u,y,x
        k,px=x;A=self.chains[k]
        if y is None:return min(px+D[A.a][v],A.length-px+D[A.b][v])
        h,py=y;B=self.chains[h]
        if k==h:
            delta=abs(px-py)
            return min(delta,A.length+D[A.a][A.b]-delta)
        left=((A.a,px),(A.b,A.length-px))
        right=((B.a,py),(B.b,B.length-py))
        return min(l+D[a][b]+r for a,l in left for b,r in right)

    def exact_category(self,u,v):
        if self.cc[u]!=self.cc[v]:return "disconnected"
        x=self.interior.get(u);y=self.interior.get(v)
        if x is None and y is None:return "port_port"
        if x is None or y is None:return "port_chain"
        return "same_chain" if x[0]==y[0] else "different_chain"

def floyd(n,edges):
    d=[[INF]*n for _ in range(n)]
    for v in range(n):d[v][v]=0
    for _,u,v,w in edges:
        d[u][v]=d[v][u]=min(d[u][v],w)
    for k, row_k in enumerate(d):
        for row in d:
            a=row[k]
            if a==INF:continue
            for j,b in enumerate(row_k):
                if a+b<row[j]:row[j]=a+b
    return d

def complete(p):
    return {x:p.get(x,0) for x in KEYS}

class Prefix:
    def __init__(self,items):
        # a,b hypothetical distance to each port; w demand at this original vertex.
        self.items=sorted(items,key=lambda x:(x[0]-x[1],x[3]))
        self.delta=[]
        self.W=[0];self.A=[0];self.B=[0]
        for a,b,w,v in self.items:
            self.delta.append(a-b)
            self.W.append(self.W[-1]+w)
            self.A.append(self.A[-1]+w*a)
            self.B.append(self.B[-1]+w*b)

    def eval(self,thresh,a,b,stats):
        i=bisect_right(self.delta,thresh)
        stats["binary_prefix_lookups"]+=1
        return self.at(i,a,b)

    def at(self,i,a,b):
        return a*self.W[i]+self.A[i]+b*(self.W[-1]-self.W[i])+self.B[-1]-self.B[i]

    def same_routed(self,stats):
        # min(a_i+a_j, b_i+b_j)=b_i+b_j+min(delta_i+delta_j,0).
        n=len(self.items);p=n;ans=0
        for j,(a,b,w,v) in enumerate(self.items):
            d=a-b
            while p>0 and self.delta[p-1]>=-d:
                p-=1;stats["same_routed_threshold_steps"]+=1
            k=min(j,p)
            ans+=w*(self.B[j]+b*self.W[j]+(self.A[k]-self.B[k])+d*self.W[k])
            stats["same_routed_items"]+=1
        return ans

def same_path(t,dk,W,stats):
    # If x<=y, min(y-x, length+dk-y+x). Ties counted in direct branch.
    radius=(t.length+dk)//2
    ans=0;j=0
    prefix=[0];moment=[0]
    for x,v in t.places:
        prefix.append(prefix[-1]+W[v]);moment.append(moment[-1]+W[v]*x)
    for k,(y,v) in enumerate(t.places):
        while j<k and t.places[j][0]<y-radius:
            j+=1;stats["same_path_threshold_steps"]+=1
        far=(t.length+dk-y)*prefix[j]+moment[j]
        near=y*(prefix[k]-prefix[j])-(moment[k]-moment[j])
        ans+=W[v]*(far+near)
        stats["same_path_items"]+=1
    return ans

def cross(p,q,A,B,D,stats):
    # Cross of groups with two interfaces A and B. All members of A's group must lie
    # in different original chains from those of B's group (or different bundles).
    # Swap to scan fewer items with binary lookups, or use the monotone threshold sweep.
    if len(p.items)>len(q.items):return cross(q,p,B,A,D,stats)
    d00,d01=D[A[0]][B[0]],D[A[0]][B[1]]
    d10,d11=D[A[1]][B[0]],D[A[1]][B[1]]
    alpha0=d10-d00;alpha1=d11-d01
    ns,nt=len(p.items),len(q.items)
    by_bisect=ns*(1+nt.bit_length())<=ns+nt
    idx=0;prev=None;ans=0
    seq=p.items if alpha0<=alpha1 else reversed(p.items)
    for a,b,w,v in seq:
        c=min(a+d00,b+d10)
        d=min(a+d01,b+d11)
        t=d-c
        assert prev is None or prev<=t
        prev=t
        stats["cross_items_scanned"]+=1
        if by_bisect:
            ans+=w*q.eval(t,c,d,stats)
        else:
            while idx<nt and q.delta[idx]<=t:
                idx+=1;stats["cross_threshold_steps"]+=1
            ans+=w*q.at(idx,c,d)
    return ans

def common_terms(day,weights):
    r=Counter()
    comp_weight=[sum(weights[v] for v in comp) for comp in day.parts]
    s=0
    for w in comp_weight:
        r["disconnected"]+=PENALTY*s*w;s+=w
    for u,v in combinations(day.ports,2):
        if day.cc[u]==day.cc[v]:
            r["port_port"]+=weights[u]*weights[v]*day.D[u][v]
    return r

def chainwise(day,weights):
    r=common_terms(day,weights)
    count=Counter()
    all_profiles=[]
    for k,t in day.nonempty:
        d=day.D[t.a][t.b]
        pp=Prefix([(x,t.length-x,weights[v],v) for x,v in t.places])
        all_profiles.append(((t.a,t.b),pp))
        r["same_chain"]+=same_path(t,d,weights,count)
    for A,p in all_profiles:
        for z in day.ports:
            if day.cc[z]!=day.cc[A[0]]:continue
            l,rr=day.D[A[0]][z],day.D[A[1]][z]
            count["port_objects"]+=1
            r["port_chain"]+=weights[z]*p.eval(rr-l,l,rr,count)
    for (A,p),(B,q) in combinations(all_profiles,2):
        if day.cc[A[0]]!=day.cc[B[0]]:continue
        count["cross_objects"]+=1
        r["different_chain"]+=cross(p,q,A,B,day.D,count)
    return complete(r),dict(count)

def bucketwise(day,weights):
    r=common_terms(day,weights)
    count=Counter()
    grouped=defaultdict(list)
    for k,t in day.nonempty:
        dk=day.D[t.a][t.b]
        pp=[]
        for x,v in t.places:
            a=min(x,t.length-x+dk);b=min(t.length-x,x+dk)
            assert a-b==max(-dk,min(dk,2*x-t.length))
            pp.append((a,b,weights[v],v))
        grouped[(t.a,t.b)].append(pp)
        r["same_chain"]+=same_path(t,dk,weights,count)
    profiles=[]
    for ends,ps in sorted(grouped.items()):
        p=Prefix([x for q in ps for x in q])
        profiles.append((ends,p))
        if len(ps)>1:
            routed=p.same_routed(count)
            for group in ps:routed-=Prefix(group).same_routed(count)
            assert routed>=0
            r["different_chain"]+=routed
        for z in day.ports:
            if day.cc[z]!=day.cc[ends[0]]:continue
            l,rr=day.D[ends[0]][z],day.D[ends[1]][z]
            count["port_objects"]+=1
            r["port_chain"]+=weights[z]*p.eval(rr-l,l,rr,count)
    for (A,p),(B,q) in combinations(profiles,2):
        if day.cc[A[0]]!=day.cc[B[0]]:continue
        count["cross_objects"]+=1
        r["different_chain"]+=cross(p,q,A,B,day.D,count)
    return complete(r),dict(count)

def compare(n,edges,mask,demands,stats):
    work=[(i,*e) for i,e in enumerate(edges) if mask>>i&1==0]
    day=Day(n,work)
    truth=floyd(n,work)
    ij=[]
    fatal=0
    for u,v in combinations(range(n),2):
        d=truth[u][v]
        assert (day.cc[u]!=day.cc[v])==(d==INF)
        val=PENALTY if d==INF else d
        assert day.dist(u,v)==val,(n,edges,mask,u,v,day.dist(u,v),val)
        if d==INF:fatal+=1
        ij.append((u,v,val,day.exact_category(u,v)))
    stats["shape_cases"]+=1
    stats["raw_pairs_exact"]+=len(ij)
    stats["disconnected_shape_cases"]+=fatal>0
    stats["pure_cycle_descriptors"]+=day.types["pure_cycle"]
    stats["returning_ear_descriptors"]+=day.types["returning_ear"]
    payload=[]
    for weights in demands:
        require=Counter()
        for u,v,val,kind in ij:
            require[kind]+=weights[u]*weights[v]*val
        expected=complete(require)
        a,c=chainwise(day,weights)
        b,k=bucketwise(day,weights)
        assert a==b==expected,(n,edges,mask,weights,a,b,expected)
        stats["weight_comparisons"]+=1
        payload.append(dict(buckets=len({(z.a,z.b) for _,z in day.nonempty}),
           nonempty_chains=len(day.nonempty),ports=len(day.ports),vertices=n,total=sum(expected.values()),
           pieces=expected,core_arc_scans=day.relax_slots_core,original_arc_scans=day.relax_slots_original,
           core_edges=day.shortcut_edges,old_edges=len(work),full_pair_restoration=len(ij),rules_chainwise=c,rules_bucketwise=k))
    return payload

def prism(w):
    raw=[]
    for side in (0,w):
        raw.extend((side+i,side+(i+1)%w) for i in range(w))
    raw.extend((i,w+i) for i in range(w))
    edges=[]
    for i,(u,v) in enumerate(raw):edges.extend(((u,2*w+i,1),(2*w+i,v,1)))
    return 2*w+len(raw),edges

def arbitrary_region_counterexample():
    # Same shortcut and endpoint profiles; a dense interior pair distance can differ.
    base=[(0,0,2,1),(1,0,3,1),(2,1,2,1),(3,1,3,1)]
    other=base+[(4,2,3,1)]
    d,d2=floyd(4,base),floyd(4,other)
    profile=(d[0][1],d[2][0],d[2][1],d[3][0],d[3][1])
    assert profile==(d2[0][1],d2[2][0],d2[2][1],d2[3][0],d2[3][1])
    assert [d[2][3],d2[2][3]]==[2,1]
    return dict(port_profiles=profile,internal_pair_distances=[2,1])

def main():
    p=ArgumentParser()
    p.add_argument("fixtures",type=Path)
    args=p.parse_args()
    stats=Counter();families=[]
    for case in json.loads(args.fixtures.read_text()):
        C=Counter()
        n=case["n"]; e=case["edges"];weights=case["weighted"]
        for mask in range(1<<len(e)):
            compare(n,e,mask,([1]*n,weights),C)
        families.append(dict(name=case["name"],**C))
        stats.update(C)
    assert stats["shape_cases"]==408 and stats["weight_comparisons"]==816
    C=Counter();N=4
    possible=tuple(combinations(range(N),2))
    for code in range(3**len(possible)):
        e=[];k=code
        for i,(a,b) in enumerate(possible):
            q=k%3;k//=3
            if q:e.append((a,b,1+i%3))
            if q==2:e.append((a,b,1+i%3+i%2))
        compare(N,e,0,([1]*N,[2,1,0,3]),C)
        if e:compare(N,e,1<<((7*code+1)%len(e)),([1]*N,[2,1,0,3]),C)
    assert C["shape_cases"]==1457 and C["weight_comparisons"]==2914
    families.append(dict(name="all_base3_multigraphs",**C));stats.update(C)
    fixed=[]
    k=64
    for name,n,edges in (
        ("unit_path_64",k,[(u,u+1,1) for u in range(k-1)]),
        ("parallel_middle_64",k+2,[e for i in range(k) for e in ((0,i+2,1),(i+2,1,1))]),
        ("subdivided_prism_6",*prism(6))):
        r,=compare(n,edges,0,([1]*n,),stats);fixed.append(dict(name=name,**r))
    assert fixed[0]["total"]==k*(k*k-1)//6
    assert fixed[1]["total"]==k*k+k+2
    assert fixed[1]["buckets"]==1 and fixed[1]["rules_chainwise"]["cross_objects"]==k*(k-1)//2
    assert stats["weight_comparisons"]==3733 and stats["shape_cases"]==1868
    summary=dict(counts=dict(stats),fixed_scales=fixed,families=families,
        abstract_counterexample=arbitrary_region_counterexample(),
        proof_example=dict(same_chain_direct=8,same_chain_use_shortcut=3,
                           midpoint_tie=5,unreachable_penalty=PENALTY))
    named=json.loads(args.fixtures.read_text())
    t=Day(5,[(i,*e) for i,e in enumerate(named[0]["edges"])])
    assert t.dist(2,3)==3
    t=Day(5,[(i,*e) for i,e in enumerate(named[1]["edges"])])
    assert t.dist(2,3)==5
    print(json.dumps(summary,indent=2,sort_keys=True))

if __name__=="__main__":main()
