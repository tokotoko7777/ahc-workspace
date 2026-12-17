"""Coordinate-based, first-move BFS reference. Never imports candidate graph code."""
from collections import deque

def literal_adj(h,w,r,c):
    if r>0: yield (r-1,c),0
    if r<h-1: yield (r+1,c),1
    if c>0: yield (r,c-1),2
    if c<w-1: yield (r,c+1),3

def reachable(h,w,allowed,origin):
    if origin not in allowed:
        return {}
    visited={origin:(0,None)}
    q=deque([origin])
    while q:
        x=q.popleft()
        d,j=visited[x]
        for p,k in literal_adj(h,w,*x):
            if p in allowed and p not in visited:
                visited[p]=(d+1,k if j is None else j)
                q.append(p)
    return visited

def visible(h,w,p,real):
    r,c=p
    a=( ((i,c) for i in range(r-1,-1,-1)),
        ((i,c) for i in range(r+1,h)),
        ((r,i) for i in range(c-1,-1,-1)),
        ((r,i) for i in range(c+1,w)) )
    ans=[]
    for axis in a:
        for x in axis:
            ans.append(x)
            if x not in real:
                break
    return ans

def literal(g,real,order):
    h,w=g.h,g.w
    S,F=g.b[0],g.b[-1]
    toid=lambda p: p[0]*w+p[1]
    conv=lambda p: None if p is None else toid(p)
    canon=lambda seq: sorted(map(toid,seq))
    assert real <= g.initial and S in real and F in real
    assert F in reachable(h,w,real,S)
    priority={x:i for i,x in enumerate(order)}
    assert len(priority)==len(order)==h*w-1 and set(order)==g.cells-{S}
    p=S
    known={S}
    target=None
    consumed=0
    out=[]
    seen_states=set()
    while p!=F:
        s=(p,frozenset(known),target,consumed)
        assert s not in seen_states
        seen_states.add(s)
        dots=visible(h,w,p,real)
        new=[x for x in dots if x not in known]
        known.update(new)
        component=reachable(h,w,g.cells-(known-real),p)
        eligible=component.keys()-known
        old=target
        before=consumed
        skipped=[]
        if F in known:
            why="flower-visible"
            target=F
        elif old in eligible:
            why="keep"
        else:
            why="initial" if old is None else ("known" if old in known else "unreachable")
            # Pick by GLOBAL minimum priority; don't reuse the cursor algorithm.
            target=min(eligible,key=priority.__getitem__)
            q=priority[target]+1
            assert q>consumed
            skipped=list(order[consumed:q-1])
            consumed=q
        d,mv=component[target]
        assert d>0 and mv is not None
        nxt=next(q for q,j in literal_adj(h,w,*p) if j==mv)
        assert nxt in real
        row=[toid(p),list(map(toid,dots)),list(map(toid,new)),canon(known),
             canon(component),canon(eligible),[toid(x) for x in dots if x not in real],
             conv(old),toid(target),why,
             before,consumed,list(map(toid,skipped)),toid(nxt)]
        out.append(row)
        p=nxt
    return out

def literal_edge_totals(g,rows):
    from collections import Counter
    w=g.w
    xy=lambda k: divmod(k,w)
    positions=[xy(rows[0][0])]+[xy(row[-1]) for row in rows]
    assert positions[0]==g.b[0] and positions[-1]==g.b[-1]
    assert all(abs(p[0]-q[0])+abs(p[1]-q[1])==1 for p,q in zip(positions,positions[1:]))
    oriented=Counter(zip(positions,positions[1:]))
    bf=[oriented[x,y] for x,y in zip(g.b,g.b[1:])]
    br=[oriented[y,x] for x,y in zip(g.b,g.b[1:])]
    bridge=oriented[g.c,g.v]-oriented[g.v,g.c]
    bridge_phys=sum(k for (p,q),k in oriented.items() if g.c in (p,q))
    bb=g.b.index(g.z)-g.b.index(g.a)
    main_p={p:i for i,p in enumerate(g.b)}
    main_hits=[i for i,p in enumerate(positions) if p in main_p]
    cross=[(i,j,main_p[positions[i]],main_p[positions[j]],j-i)
           for i,j in zip(main_hits,main_hits[1:])
           if {positions[i],positions[j]}=={g.a,g.z} and g.c in positions[i+1:j]]
    return (bf,br,bridge*bb,bridge_phys,len(rows)-sum(bf)-sum(br),cross)
