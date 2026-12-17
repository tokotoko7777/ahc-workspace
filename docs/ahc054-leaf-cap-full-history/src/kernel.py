"""Static artificial geometry, flattened real walk, and an exact flow audit."""
from collections import deque

DIR=((-1,0),(1,0),(0,-1),(0,1))

class Grid:
    def __init__(self,g):
        self.g=g
        self.n=g.h*g.w
        self.adj=[tuple((r+dr)*g.w+c+dc if 0<=r+dr<g.h and 0<=c+dc<g.w else -1
                        for dr,dc in DIR)
                  for r in range(g.h) for c in range(g.w)]
        self.b=tuple(map(self.id,g.b))
        self.s,self.f=self.b[0],self.b[-1]
        self.i,self.j=self.b.index(self.id(g.a)),self.b.index(self.id(g.z))
        self.ib={v:i for i,v in enumerate(self.b)}
        self.old=frozenset(map(self.id,g.old))
        self.initial=frozenset(map(self.id,g.initial))
        self.c=self.id(g.c)

        self.alpha=self.ib.copy()
        self.depth={v:0 for v in self.b}
        q=deque(self.b)
        while q:
            v=q.popleft()
            for x in self.adj[v]:
                if x in self.old and x not in self.alpha:
                    self.alpha[x]=self.alpha[v]
                    self.depth[x]=self.depth[v]+1
                    q.append(x)
        assert set(self.alpha)==self.old

    def id(self,p):
        return p[0]*self.g.w+p[1]

    def point(self,v):
        return divmod(v,self.g.w)

    def bmask(self,r):
        return [v in r for v in range(self.n)]

    def distance(self,r,u):
        assert r[u]
        d=[-1]*self.n
        d[u]=0
        q=[u]
        inspect=0
        for v in q:
            for x in self.adj[v]:
                if x<0:
                    continue
                inspect+=1
                if r[x] and d[x]<0:
                    d[x]=d[v]+1
                    q.append(x)
        return d,inspect

    def inspect(self,r):
        assert r<=self.initial and self.s in r and self.f in r
        d,w=self.distance(self.bmask(r),self.s)
        assert sum(k>=0 for k in d)==len(r)
        assert d[self.f]>=0
        edges=sum(x in r for v in r for x in self.adj[v])
        assert edges%2==0
        return {"d":d[self.f],"edges":edges//2,"size":len(r),"checks":w}

    def contacts(self,x):
        return [p for p in self.adj[x] if p in self.old]

    def admissible(self,x):
        if x not in self.initial-self.old: return None,"not-original-free"
        uv=self.contacts(x)
        if len(uv)!=2: return None,"contact-count"
        u,v=sorted(uv,key=self.alpha.__getitem__)
        i,j=self.alpha[u],self.alpha[v]
        if i==j: return None,"same-anchor"
        if not (0<i<j<len(self.b)-1) or u in self.ib or v in self.ib:
            return None,"not-two-interior-branches"
        l=self.depth[u]+2+self.depth[v]
        if l<j-i:
            return None,"shorter"
        return {"u":u,"v":v,"i":i,"j":j,"span":j-i,"ell":l},"pass"

    def onewalk(self,r,priority):
        assert len(priority)==self.n-1 and set(priority)==set(range(self.n))-{self.s}
        real=self.bmask(r)
        is_seen=[False]*self.n
        is_known_wall=[False]*self.n
        is_seen[self.s]=True
        p=self.s
        old=None
        cursor=0
        rows=[]
        prev_el=set(priority)
        states=set()
        work={"walk_bfs_neighbor_checks":0,"scan_tiles":0,"lookups":0}
        while p!=self.f:
            state=(p,tuple(is_seen),old,cursor)
            assert state not in states, "no progress in legal synthetic replay"
            states.add(state)
            dots=[]
            new=[]
            for k in range(4):
                x=self.adj[p][k]
                while x>=0:
                    dots.append(x)
                    if not is_seen[x]:
                        is_seen[x]=True
                        is_known_wall[x]=not real[x]
                        new.append(x)
                    if not real[x]:
                        break
                    x=self.adj[x][k]
            work["scan_tiles"]+=len(dots)
            valid=[not b for b in is_known_wall]
            d,w=self.distance(valid,p)
            work["walk_bfs_neighbor_checks"]+=w
            reachable=[x for x,d0 in enumerate(d) if d0>=0]
            elig={x for x in reachable if not is_seen[x]}
            assert elig<=prev_el
            prev_el=elig
            old_cursor=cursor
            skipped=[]
            g=old
            if is_seen[self.f]:
                why="flower-visible"
                g=self.f
            elif old in elig:
                why="keep"
            else:
                why="initial" if old is None else ("known" if is_seen[old] else "unreachable")
                while cursor<len(priority) and priority[cursor] not in elig:
                    skipped.append(priority[cursor])
                    cursor+=1
                assert cursor<len(priority), "full tape exhausted"
                g=priority[cursor]
                cursor+=1
                work["lookups"]+=cursor-old_cursor
            dst,w=self.distance(valid,g)
            work["walk_bfs_neighbor_checks"]+=w
            assert dst[p]>0
            nxt=next(x for x in self.adj[p] if x>=0 and dst[x]==dst[p]-1)
            assert nxt in r and real[p]
            rows.append([p,dots,new,[x for x,k in enumerate(is_seen) if k],
                         reachable,sorted(elig),[x for x in dots if is_known_wall[x]],
                         old,g,why,old_cursor,
                         cursor,skipped,nxt])
            p,old=nxt,g
            assert len(rows)<=4*self.n*self.n
        return rows,work

    def flow(self,r,rows):
        alpha=self.alpha.copy()
        if self.c in r-self.old:
            alpha[self.c]=self.i
        for x in r-self.old-set(alpha):
            y=self.contacts(x)
            assert len(y)==1
            alpha[x]=alpha[y[0]]
        cuts=[0]*(len(self.b)-1)
        cf=[0]*len(cuts)
        cr=cf.copy()
        bf=cf.copy()
        rr=cf.copy()
        bpseq=[]
        if self.n <= 0 or len(cuts)<1:
            raise AssertionError("bad physical main route")
        prev=self.s
        seg=[self.s]
        steps_out=bridge_edges=0
        sign=0
        reverse=0
        for k,row in enumerate(rows,1):
            u,v=row[0],row[-1]
            assert u==prev and v in self.adj[u] and u in r and v in r
            prev=v
            iu,iv=alpha[u],alpha[v]
            a,b=sorted((iu,iv))
            db=iv-iu
            is_main=u in self.ib and v in self.ib
            seg.append(v)
            if self.c in (u,v):
                bridge_edges+=1
            if v in self.ib:
                if seg[0] in self.ib and {alpha[seg[0]],iv}=={self.i,self.j} and self.c in seg:
                    assert all(w not in self.ib for w in seg[1:-1])
                    assert all(y in self.adj[x] for x,y in zip(seg,seg[1:]))
                    bpseq.append({"begin_step":k-len(seg)+1,"end_step":k,
                                 "from":alpha[seg[0]],"to":iv,"length":len(seg)-1,"cells":seg})
                seg=[v]
            if is_main:
                assert abs(db)==1
                if db>0:
                    bf[a]+=1
                else:
                    rr[a]+=1
                    reverse+=1
            else:
                steps_out+=1
                if db:
                    assert self.c in (u,v) and (a,b)==(self.i,self.j)
                    sign+=db
                    for s in range(a,b):
                        (cf if db>0 else cr)[s]+=1
            for s in range(a,b):
                cuts[s]+=1 if db>0 else -1
            # Independent sum of actual main and bridge counts at EVERY prefix.
            assert all(cuts[s]==bf[s]-rr[s]+cf[s]-cr[s]==int(s<iv)
                       for s in range(len(cuts)))
            assert k==iv+2*reverse-sign+steps_out
        assert prev==self.f
        return {"T":len(rows),"R":reverse,"bridge_sign":sign,"off":steps_out,
                "B_steps":sum(bf)+sum(rr),"bridge_edges":bridge_edges,
                "full_crosses":bpseq,"B_front":bf,"B_back":rr,
                "C_front":cf,"C_back":cr}
