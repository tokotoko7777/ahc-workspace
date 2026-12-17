#!/usr/bin/env python3
"""AHC045 fixed oracle-tape forest reassignment. The planner accepts only a public JSON instance."""
import argparse, collections, dataclasses, functools, itertools, json, math, random, sys

@dataclasses.dataclass(frozen=True)
class Slot:
    group:int
    piece:tuple
    cut:int

def edge(a,b,n):
    assert a!=b
    return min(a,b)*n+max(a,b)

def pairs(u,n):
    return divmod(u,n)

def oracle(P,coords,n):  # Synthetic testcase only; production planner never uses coordinates.
    def dist(e):
        a,b=pairs(e,n)
        return math.isqrt(sum((i-j)**2 for i,j in zip(coords[a],coords[b])))
    L=sorted((dist(e),e) for a,b in itertools.combinations(P,2) for e in (edge(a,b,n),))
    uf={i:i for i in P}
    def root(i):
        while i!=uf[i]:
            i=uf[i]
        return i
    T=[]
    for d,e in L:
        a,b=pairs(e,n);x,y=root(a),root(b)
        if x!=y:
            uf[x]=y;T.append([a,b])
    assert len(T)==len(P)-1
    return sorted(T)

def valid(n,S,G,T):
    seen=set()
    for k,g,h in zip(S,G,T,strict=True):
        p={i:i for i in g}
        assert len(g)==len(p)==k and not seen.intersection(g) and len(h)==k-1
        seen.update(g)
        def leader(u):
            while p[u]!=u:u=p[u]
            return u
        for a,b in h:
            assert a in p and b in p
            x,y=leader(a),leader(b)
            assert x!=y
            p[x]=y
    assert seen==set(range(n))

class Receipts:
    def __init__(self,n,tape):
        self.n=n;self.E=collections.defaultdict(dict);self.cache={}
        self.items=tape
        for q,(s,t) in enumerate(tape):
            s=tuple(s);assert len(s)==len(set(s)) and len(t)+1==len(s)
            adj={v:[] for v in s}
            for a,b in t:
                f=edge(a,b,n)
                adj[a].append((b,f));adj[b].append((a,f))
            for a in s:
                def visit(b,last,path):
                    if b>a and len(path)>1:
                        e=edge(a,b,n)
                        for f in path:
                            word=self.E[e]
                            if f not in word:word[f]=q
                    # Existing judge returns a spanning tree. Track recursion only along its unique paths.
                    for c,j in adj[b]:
                        if c!=last:visit(c,b,path+(j,))
                visit(a,-1,())
    def down(self,e,depth):
        key=e,depth
        if key in self.cache:return self.cache[key]
        out={};current={e:(0,(e,))}
        for _ in range(depth):
            after={}
            for q,(d,S) in current.items():
                for f in self.E.get(q,{}):
                    assert f not in S   # Kruskal keys are totally ordered; no comparison cycle is possible.
                    new=d+int(f>q),S+(f,)
                    old=after.get(f)
                    if old is None or new>old:after[f]=new
            for f,(z,chain) in after.items():
                one=(z,-len(chain),chain)
                if f not in out or one>out[f]:out[f]=one
            current=after
            if not current:break
        out={f:(cc[0],cc[2]) for f,cc in out.items()}
        self.cache[key]=out
        return out
    def certify(self,chain):
        return [self.E[a][b] for a,b in zip(chain,chain[1:])]

def get_slots(n,S,G,T,L,size):
    slots=[];free=[-1]*n;part=[-1]*n;by=collections.defaultdict(list);core=[]
    for i,g in enumerate(G):
        if len(g)<=L:
            core.append(set(g));continue
        adj={v:[] for v in g}
        for a,b in T[i]:
            adj[a].append(b);adj[b].append(a)
        def rooted(r):
            par={r:-1};bfs=[r]
            for v in bfs:
                for u in adj[v]:
                    if u!=par[v]:
                        bfs.append(u);par[u]=v
            z={v:1 for v in g}
            for v in reversed(bfs[1:]):z[par[v]]+=z[v]
            return bfs,par,z
        bfs,par,z=rooted(min(g))
        center=min(g,key=lambda p:(max([len(g)-z[p]]+[z[v] for v in adj[p] if v!=par[p]]),p))
        bfs,par,z=rooted(center)
        in_pieces=set()
        for v in bfs[1:]:
            if z[v]!=size:continue
            selected=[v]
            for u in selected:
                selected.extend(x for x in adj[u] if x!=par[u])
            assert len(selected)==size and not in_pieces.intersection(selected)
            cut=edge(v,par[v],n)
            b=Slot(i,tuple(sorted(selected)),cut)
            for u in selected:part[u]=len(slots)
            by[i].append(len(slots));slots.append(b)
            in_pieces.update(selected)
        for v in g:
            if v not in in_pieces:free[v]=i
        core.append(set(g)-in_pieces)
        assert core[-1] and center in core[-1]
    for s in slots:
        a,b=pairs(s.cut,n)
        assert (a in s.piece and b in core[s.group]) or (b in s.piece and a in core[s.group])
    return slots,free,part,by,core

def bounds(A,B):
    a,b,c,d=A; e,f,g,h=B
    x=max(0,a-f,e-b);y=max(0,c-h,g-d)
    X=max(abs(a-f),abs(e-b));Y=max(abs(c-h),abs(g-d))
    lo=math.isqrt(x*x+y*y);hi=math.isqrt(X*X+Y*Y)
    px=int((a+b)//2-(e+f)//2);py=int((c+d)//2-(g+h)//2)
    return lo,hi,math.isqrt(px*px+py*py)

def get_arcs(n,boxes,slots,free,part,by,R,depth,kind,price_filter=True):
    @functools.lru_cache(None)
    def value(e):
        a,b=pairs(e,n);return bounds(boxes[a],boxes[b])
    arcs={};raw=set();refcount=direct=0
    scale=20000*n+1
    for k,s in enumerate(slots):
        cand=R.down(s.cut,depth)
        refcount+=len(cand);direct+=len(R.E.get(s.cut,{}))
        for f,(min_gain,path) in cand.items():
            a,b=pairs(f,n)
            if free[b]<0 or part[a]<0:a,b=b,a
            if a not in range(n) or part[a]<0 or free[b]<0:continue
            i=part[a];g=free[b]
            if g==slots[i].group or g not in by:continue
            e=s.cut
            if kind=='donor':
                if i!=k:continue
                dest=by[g]
            else:
                if g!=s.group:continue
                dest=(k,)
            v0,_,md0=value(e);_,v1,md1=value(f)
            low=max(min_gain,v0-v1)
            diff=md0-md1
            weight=low*scale+max(0,diff)+int(not price_filter)
            for j in dest:
                assert i!=j
                raw.add((i,j))
                if price_filter and weight<=0:continue
                offer=(weight,low,diff,-f,path)
                if (i,j) not in arcs or offer>arcs[i,j]:arcs[i,j]=offer
    return arcs,dict(ordinal_edges_after_depth=refcount,direct=direct,raw_arcs=len(raw))

def best_assign(n,arcs):
    import numpy as np
    from scipy.optimize import linear_sum_assignment
    if not arcs:return list(range(n))
    bank=np.full((n,n),-1_000_000_000_000,dtype=np.int64)
    np.fill_diagonal(bank,0)
    for (i,j),z in arcs.items():bank[i,j]=z[0]
    a,b=linear_sum_assignment(bank,maximize=True)
    assert list(a)==list(range(n))
    assert all(i==j or (i,j) in arcs for i,j in zip(a,b))
    return list(map(int,b))

def best_reciprocal(n,arcs):
    adj=[set() for i in range(n)];weights={}
    for (a,b),z in arcs.items():
        if a<b and (b,a) in arcs:
            w=z[0]+arcs[b,a][0];weights[a,b]=w;weights[b,a]=w
            adj[a].add(b);adj[b].add(a)
    res=list(range(n));visited=set();certified=True
    for r in range(n):
        if not adj[r] or r in visited:continue
        q=[r];visited.add(r)
        for a in q:
            for b in sorted(adj[a]):
                if b not in visited:visited.add(b);q.append(b)
        if len(q)>21:
            certified=False
            # Never use partial values as the optimum of large matched-control components.
            continue
        pos={v:i for i,v in enumerate(q)}
        masks=[sum(1<<pos[v] for v in adj[u]) for u in q]
        @functools.lru_cache(None)
        def solve(S):
            if S==0:return (0,())
            i=(S&-S).bit_length()-1;z=S^(1<<i)
            best=solve(z);u=q[i]
            N=z&masks[i]
            while N:
                b=N&-N;N^=b;j=b.bit_length()-1
                val,path=solve(z^b)
                alt=val+weights[u,q[j]],path+((u,q[j]),)
                if alt>best:best=alt
            return best
        score,choose=solve((1<<len(q))-1)
        for a,b in choose:res[a]=b;res[b]=a
    return res,certified,len(weights)//2

def all_cycles(put):
    seen=set();z=[]
    for p,i in enumerate(put):
        if p==i or p in seen:continue
        seq=[];q=p
        while q not in seen:
            seq.append(q);seen.add(q);q=put[q]
        assert q==p and len(seq)>1
        z.append(seq)
    return z

def apply(n,S,G,T,slots,core,part,choice,arcs,R,kind):
    h=[set(x) for x in core];W=[[] for _ in T]
    branch=collections.defaultdict(list)
    off={s.cut for s in slots}
    assert len(off)==len(slots)
    for i,t in enumerate(T):
        for a,b in t:
            k=edge(a,b,n)
            if k in off:continue
            j=part[a]
            if j>=0:
                assert part[b]==j
                branch[j].append(sorted([a,b]))
            else:
                assert part[b]<0
                W[i].append(sorted([a,b]))
    acc=bound=aux=0;out=[]
    used_sponsors=set();cut_removed=set();new_rds=set()
    for i,j in enumerate(choice):
        s=slots[i];d=slots[j];g=d.group
        h[g].update(s.piece)
        W[g].extend(branch[i])
        assert len(branch[i])+1==len(s.piece)
        if i==j:
            f=s.cut
        else:
            score,lo,md,ff,path=arcs[i,j]
            f=-ff;ref=i if kind=='donor' else j
            e=slots[ref].cut
            assert e not in used_sponsors and f not in new_rds and f not in off
            used_sponsors.add(e);cut_removed.add(s.cut);new_rds.add(f)
            assert path[0]==e and path[-1]==f
            a,b=pairs(f,n)
            assert (a in s.piece and b in core[g]) or (b in s.piece and a in core[g])
            q=R.certify(path)
            out.append(dict(s=i,d=j,old=s.group,new=g,old_cut=s.cut,ref=e,f=f,path=path,witness=q,lb=lo))
            acc+=score;bound+=lo;aux+=md
        W[g].append(list(pairs(f,n)))
    assert used_sponsors==cut_removed and len(new_rds)==len(cut_removed)
    A=[sorted(z) for z in h];B=[sorted(x) for x in W]
    valid(n,S,A,B)
    a0={edge(x,y,n) for k in T for x,y in k};a1={edge(x,y,n) for k in B for x,y in k}
    assert a0-a1==cut_removed and a1-a0==new_rds
    return A,B,dict(pseudo=acc,lower=bound,center_gain=aux,proof=out,cycles=all_cycles(choice))

def planner(data,weak=False):
    n,L=data['n'],data['L'];S=data['sizes'];B=data['boxes'];q=data['tape'];G=data['group'];T=data['tree']
    assert len(B)==n and all(2<=len(x)<=L for x,y in q)
    valid(n,S,G,T);R=Receipts(n,q)
    sols={};summary={}
    for r in (1,2,3):
        slots,core_of,part,by,core=get_slots(n,S,G,T,L,r)
        for scope in (1,4):
            for kind in ('donor','recipient'):
                key=f'{r}.{scope}.{kind}'
                arcs,diag=get_arcs(n,B,slots,core_of,part,by,R,scope,kind,price_filter=not weak)
                a=best_assign(len(slots),arcs);b,known,m=best_reciprocal(len(slots),arcs)
                A,W,sol=apply(n,S,G,T,slots,core,part,a,arcs,R,kind)
                C,Z,cmp=apply(n,S,G,T,slots,core,part,b,arcs,R,kind)
                assert sol['pseudo']>=cmp['pseudo']
                for i,count in enumerate(S):
                    if count<=L:
                        assert A[i]==sorted(G[i])==C[i]
                        assert W[i]==sorted(map(sorted,T[i]))==Z[i]
                sols[key]=dict(new=A,edges=W,swap_group=C,swap_edges=Z)
                summary[key]=dict(pieces=len(slots),arcs=len(arcs),reciprocal_arcs=m,exact_pair=known,
                     groups=len(by),summary=sol,pair=cmp,**diag)
    return sols,summary

def synthetic():
    xy=[(100,100),(101,100),(100,101),(122,100),
        (120,100),(121,100),(120,101),(109,122),
        (110,120),(111,120),(110,121),(99,98)]
    g=[list(range(0,4)),list(range(4,8)),list(range(8,12))]
    T=[[[z[0],v] for v in z[1:]] for z in g]
    q=[[3,0,4],[7,4,8],[11,8,0]]
    t=[(v,oracle(v,xy,12)) for v in q]
    B=[[x-30,x+30,y-30,y+30] for x,y in xy]
    A=dict(n=12,L=3,sizes=[4]*3,boxes=B,tape=t,group=g,tree=T)
    o,r=planner(A)
    key='1.1.donor';s,k=r[key]['summary'],r[key]['pair']
    assert len(s['cycles'])==1 and len(s['cycles'][0])==3 and not k['cycles']
    assert r[key]['exact_pair']
    def d(k):
        return sum(math.isqrt(sum((c-z)**2 for c,z in zip(xy[a],xy[b]))) for t in k for a,b in t)
    old=d(T);now=d(o[key]['edges'])
    assert now+max(s['lower'],1)<=old
    rng=random.Random(0x45C1C)
    diag=collections.Counter()
    for _ in range(240):
        n=rng.randrange(2,8)
        G=collections.defaultdict(tuple)
        for a in range(n):
            for b in range(n):
                if a!=b and rng.random()<.43:G[a,b]=(rng.randrange(1,13),)
        a=best_assign(n,G);b,ok,pairs=best_reciprocal(n,G)
        assert ok
        def val(x):return sum(G[u,v][0] for u,v in enumerate(x) if u!=v)
        choices=list(itertools.permutations(range(n)))
        best=max(val(x) for x in choices if all(i==j or (i,j) in G for i,j in enumerate(x)))
        two=max(val(x) for x in choices if all((i==j or (i,j) in G) and x[j]==i for i,j in enumerate(x)))
        assert val(a)==best and val(b)==two
        diag['assignment_better']+=best>two;diag['trials']+=1
    return dict(old=old,reassigned=now,one_input=A,
                arcs=r[key]['arcs'],lower=s['lower'],matching=dict(diag),proof=s)

def other_units():
    xy=[(100,100),(98,100),(100,98),(139,102),
        (140,100),(142,100),(140,98),(119,133),
        (120,135),(122,135),(120,137),(102,100)]
    G=[[i*4+j for j in range(4)] for i in range(3)];T=[[[a[0],v] for v in a[1:]] for a in G]
    q=[[0,3,11],[4,7,3],[8,11,7]]
    rec=[(k,oracle(k,xy,12)) for k in q]
    P=dict(n=12,L=3,sizes=[4]*3,boxes=[[x-25,x+25,y-25,y+25] for x,y in xy],
           tape=rec,group=G,tree=T)
    c,res=planner(P);key='1.1.recipient'
    s=res[key]['summary'];ds=res['1.1.donor']['summary']
    assert len(s['cycles'])==1 and len(s['cycles'][0])==3 and not ds['cycles']
    def distance(t):
        return sum(math.isqrt(sum((a-b)**2 for a,b in zip(xy[u],xy[v]))) for z in t for u,v in z)
    old=distance(T);new=distance(c[key]['edges'])
    assert new<old and old-new>=s['lower'] and not res[key]['pair']['cycles']
    # Different queries witness an indirect edge. All-equal tie fixture is ordered but never claims a strict gain.
    xx=[(100,100),(102,100),(106,100),(110,100)]
    asks=[[0,2,3],[0,1,2]]
    b=Receipts(4,[(q,oracle(q,xx,4)) for q in asks])
    x1=edge(0,3,4);x2=edge(0,2,4);x3=edge(0,1,4)
    assert x3 not in b.down(x1,1) and b.down(x1,2)[x3][1]==(x1,x2,x3)
    zz=[(1,1)]*4
    c=Receipts(4,[(q,oracle(q,zz,4)) for q in [(0,1,2),(1,2,3),(0,1,3),(0,2,3)]])
    assert c.E and all(lo==0 for z in c.E for lo,S in c.down(z,4).values())
    return dict(recipient_old=old,recipient_new=new,recipient_proof=s,queries=rec,
                chain=[x1,x2,x3],rank_ties=len(c.E))

def relaxed(P):
    n,L=P['n'],P['L'];S=P['sizes'];B=P['boxes'];g=P['group'];tree=P['tree'];tape=P['tape']
    owner={v:i for i,u in enumerate(g) for v in u}
    R=Receipts(n,tape)
    results={}
    for r in (1,2,3):
      slots,core_of,part,by,core=get_slots(n,S,g,tree,L,r)
      for depth in (1,4):
        stats=collections.Counter();arcs={d:{} for d in ('donor','recipient')}
        for k,z in enumerate(slots):
            all_rel=R.down(z.cut,depth);stats['source_relation_edges']+=len(all_rel)
            stats['old_cut_with_relation']+=bool(all_rel)
            for f,(_lb,proof) in all_rel.items():
                for a,b in (pairs(f,n),tuple(reversed(pairs(f,n)))):
                    i=part[a];dest=owner[b]
                    if i<0 or slots[i].group==dest:continue
                    if i==k:
                        stats['donor_cross_edge_occurrences']+=1
                        stats['donor_cross_to_small']+=S[dest]<=L
                        if dest in by:
                            for j in by[dest]:
                                if j==part[b]:continue
                                arcs['donor'].setdefault((i,j),set()).add((f,part[b]))
                    if dest==z.group and k!=part[b]:
                        stats['recipient_cross_edge_occurrences']+=1
                        arcs['recipient'].setdefault((i,k),set()).add((f,part[b]))
        for kind,A in arcs.items():
            key=f'{r}.{depth}.{kind}'
            put=best_assign(len(slots),{k:(1,) for k in A})
            cyc=all_cycles(put)
            pair,ok,np=best_reciprocal(len(slots),{k:(1,) for k in A})
            used=[]
            for i,j in enumerate(put):
                if i!=j:
                    used.append(dict(i=i,j=j,ports=sorted(A[i,j])))
            results[key]=dict(diag=dict(stats),len_slots=len(slots),arcs=len(A),ports=sum(map(len,A.values())),
                  arcs_needing_a_pin=sum(all(k>=0 for f,k in z) for z in A.values()),
                  max_moved=sum(map(len,cyc)),max_pair=sum(i!=j for i,j in enumerate(pair)),pair_known=ok,
                  pair_choices=np,witness=used,cycles=cyc)
    return results


def endpoint_density(P):
    import numpy as np
    n,L=P['n'],P['L'];S=P['sizes'];B=P['boxes'];g=P['group'];tree=P['tree'];tape=P['tape']
    R=Receipts(n,tape)
    x=np.array([(a+b)//2 for a,b,c,d in B],dtype=np.int32);y=np.array([(c+d)//2 for a,b,c,d in B],dtype=np.int32)
    M=(x[:,None]-x[None,:])**2+(y[:,None]-y[None,:])**2
    asks=collections.defaultdict(int)
    for i,(q,t) in enumerate(tape):
        for u,v in itertools.combinations(q,2):asks[edge(u,v,n)]|=1<<i
    def degree(e,f,prefix=(1<<128)-1):
        a,b=asks[e],asks[f]
        return dict(old_seen=bool(a),new_seen=bool(b),both_seen=bool(a and b),
                 same_query=bool(a&b),same_first128=bool(a&b&prefix),
                 favored_direct=f in R.E.get(e,{}),worse_direct=e in R.E.get(f,{}),
                 favored_chain=f in R.down(e,4),worse_chain=e in R.down(f,4))
    aggregate={}
    for r in (1,2,3):
        slots,core_of,part,by,core=get_slots(n,S,g,tree,L,r)
        donor=collections.Counter();recipient=collections.Counter();per_sponsor=collections.Counter()
        centers=collections.Counter()
        for i,a in enumerate(slots):
            known=np.min(M[np.array(a.piece)],axis=0)
            order=np.lexsort((np.arange(n),known))
            done={a.group}
            for pp in order:
                v=int(pp);h=core_of[v]
                if h in done or h not in by:continue
                done.add(h)
                u=min(a.piece,key=lambda p2:(M[p2,v],p2))
                w=edge(u,v,n)
                z=degree(a.cut,w)
                donor.update(one=1);donor.update(z)
                df=[]
                for j in by[h]:
                    q=degree(slots[j].cut,w)
                    per_sponsor.update(one=1);per_sponsor.update(q);df.append(q)
                assert df
                recipient.update(one=1);recipient.update({k:any(x[k] for x in df) for k in z})
                old_a,old_b=pairs(a.cut,n)
                centers['donor_center_prefers']+=int(M[old_a,old_b]>known[v])
                centers['target_slots']+=len(df)
                if len(done)==4:break
        aggregate[str(r)]=dict(slots=len(slots),groups=len(by),donor=dict(donor),
                   recipient_any=dict(recipient),recipient_pair_pool=dict(per_sponsor),
                   alternatives=dict(centers))
    return aggregate

def main():
    a=argparse.ArgumentParser()
    a.add_argument('--mode',choices=['original','weak','relaxed','density','synthetic'],default='original')
    p=a.parse_args()
    if p.mode=='synthetic':
        z=dict(main=synthetic(),more=other_units())
    else:
        q=json.load(sys.stdin)
        if p.mode=='density':z=endpoint_density(q)
        elif p.mode=='relaxed':z=relaxed(q)
        else:z=planner(q,weak=p.mode=='weak')
    print(json.dumps(z,separators=(',',':')))
if __name__=='__main__':main()
