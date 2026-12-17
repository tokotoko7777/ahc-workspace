#!/usr/bin/env python3
"""Integer cert-domain diagnostics for previously saved artificial Q20 tape.
No candidate execution, clock, official scorer, or natural input.
"""
from collections import Counter
from hashlib import sha256
from itertools import chain
from math import inf, isqrt, nextafter
from pathlib import Path
import argparse
import io
import json

Q = 20
AXIS = 100_000
ROOT = 10**12
N = 20


class Reject(Exception):
    """An invalid or unsupported certificate input; does not assert official WA."""


def require(ok, reason):
    if not ok:
        raise Reject(reason)


def rgb(tok):
    require(len(tok)==7 and tok[0] in "01" and tok[1]=="." and tok[2:].isascii()
            and tok[2:].isdigit(), "input pigment format")
    a=int(tok[0])*AXIS+int(tok[2:])
    require(0<=a<=AXIS, "input pigment range")
    return a


def parent_input(raw):
    lines=raw.decode("ascii").splitlines()
    n,k,h,t,d=map(int,lines[0].split())
    require(n==N and 4<=k<=20 and h==1000 and 4000<=t<=64000 and 10<=d<=10000,
            "cert-domain input header")
    pn=[tuple(map(rgb,line.split())) for line in lines[1:]]
    require(len(pn)==k+h and all(len(a)==3 for a in pn),"input pigment rows")
    return pn[:k],pn[k:],t,d


def neighbours(u):
    r,c=divmod(u,N)
    if r:yield u-N
    if r+1<N:yield u+N
    if c:yield u-1
    if c+1<N:yield u+1


def point(r,c):
    require(0<=r<N and 0<=c<N,"coordinate domain")
    return r*N+c


class IntegerBoard:
    def __init__(self, raw, K, T):
        self.K=K
        self.T=T
        rows=raw.decode("ascii").splitlines()
        require(2*N-1<=len(rows)<=2*N-1+T,"operation cap")
        self.walls=set()
        for i, rawrow in enumerate(rows[:2*N-1]):
            row=list(map(int,rawrow.split()))
            require(len(row)==(N-1 if i<N else N) and set(row)<={0,1},"initial wall bits")
            for j,v in enumerate(row):
                u=(i if i<N else i-N)*N+j
                if v:self.walls.add((u,u+(1 if i<N else N)))
        self.commands=rows[2*N-1:]
        self.comp=[-1]*(N*N)
        self.members={}
        self.content={}
        self.pours=[0]*K
        self.served=[]
        self.stats=Counter()
        self.first_dry_join=None
        for u in range(N*N):
            if self.comp[u]<0:self.insert(self.walk(u),(0,)*K)

    def walk(self, start):
        found={start};queue=[start]
        for u in queue:
            for v in neighbours(u):
                e=min(u,v),max(u,v)
                if e not in self.walls and v not in found:
                    found.add(v);queue.append(v)
        return found

    def insert(self, cells, stock):
        id=min(cells)
        require(id not in self.members and id not in self.content,"component id collision")
        require(len(stock)==self.K and min(stock)>=0 and sum(stock)<=Q*len(cells),
                "integer capacity/mass")
        self.members[id]=cells
        self.content[id]=stock
        for u in cells:self.comp[u]=id

    def erase(self, id):
        return self.members.pop(id),self.content.pop(id)

    def toggle(self,u,v,j):
        require(v in neighbours(u),"wall endpoints not adjacent")
        edge=min(u,v),max(u,v)
        A,B=self.comp[u],self.comp[v]
        if edge in self.walls:
            self.walls.remove(edge)
            if A==B:
                self.stats["open_same_component"]+=1
                return
            a,m=self.erase(A);b,n=self.erase(B)
            if not any(m) and not any(n):
                self.stats["dry_join"]+=1
                if self.first_dry_join is None:self.first_dry_join=j
            elif any(m) and any(n):self.stats["wet_join"]+=1
            else:self.stats["one_dry_join"]+=1
            self.insert(a|b,tuple(x+y for x,y in zip(m,n)))
        else:
            self.walls.add(edge)
            require(A==B,"bad adjacency labels")
            left=self.walk(u)
            if v in left:
                self.stats["cyclic_close"]+=1
                return
            all_cells,m=self.erase(A)
            require(left and left<all_cells,"split partition")
            right=all_cells-left
            require(right==self.walk(v),"split connectivity")
            d=len(all_cells)
            # Scope for the proposed certificate: every nonempty split has
            # exactly one original pigment and integer 1/20 portions.
            require(sum(x>0 for x in m)<=1,"non-pure split outside Q20 certificate")
            a=tuple(x*len(left)//d for x in m)
            require(all(x*len(left)%d==0 for x in m),"split not integral in 1/20 units")
            b=tuple(x-y for x,y in zip(m,a))
            self.insert(left,a);self.insert(right,b)
            self.stats["dry_split" if not any(m) else "pure_split"]+=1

    def run(self,H):
        for j,line in enumerate(self.commands,1):
            f=tuple(map(int,line.split()))
            require(len(f)>=3,"bad operation")
            op,r,c,*p=f
            u=point(r,c);A=self.comp[u];w=self.content[A]
            if op==1:
                require(len(p)==1 and 0<=p[0]<self.K,"bad tube id")
                require(not any(w),"Q20 pour must enter a truly empty component")
                v=[0]*self.K;v[p[0]]=Q
                require(Q<=Q*len(self.members[A]),"overflow")
                self.content[A]=tuple(v);self.pours[p[0]]+=1
            elif op==2:
                require(not p and len(self.served)<H and sum(w)==Q,"not exactly 20 units at serve")
                self.served.append(w)
                self.content[A]=(0,)*self.K
            elif op==4:
                require(len(p)==2,"bad wall operation")
                self.toggle(u,point(*p),j)
            else:
                raise Reject("lossless Q20 excludes discard and unknown opcodes")
        require(len(self.served)==H,"wrong served count")
        for k,q in enumerate(self.pours):
            require(Q*q==sum(row[k] for row in self.served)+sum(row[k] for row in self.content.values()),
                    "whole-stream per-pigment conservation")
        return self.served


def exact_replay(raw, colors, targets, cap, D):
    board=IntegerBoard(raw,len(colors),cap)
    volumes=board.run(len(targets))
    exact_low=exact_high=0
    for units,target in zip(volumes,targets):
        d2=sum((sum(w*colors[k][axis] for k,w in enumerate(units))-Q*target[axis])**2
               for axis in range(3))
        require(0<=d2<=12_000_000_000_000,"integer squared domain")
        X=d2*ROOT*ROOT
        y=isqrt(X)
        exact_low+=y
        exact_high+=y+(y*y!=X)
    V=sum(board.pours)
    const=1+D*(V-len(targets))
    scaled=Q*10*ROOT
    # Exact score error is sum sqrt(d2)/200. If hi > lo, the upper endpoint is strict.
    lo=const+(exact_low+scaled//2)//scaled
    hi=const+(exact_high+scaled//2-(exact_high!=exact_low))//scaled
    return dict(O=len(board.commands),V=V,H=len(targets),mathematical_lo=lo,mathematical_hi=hi,
                dry_first=board.first_dry_join,flow=dict(board.stats),
                output_sha256=sha256(raw).hexdigest(),
                cum_sqrt_bounded=[exact_low,exact_high],
                served_sha256=sha256(bytes(chain.from_iterable(volumes))).hexdigest())


def witness(with_nonintegral=False):
    # All nonlisted walls are closed. H=1000 if reproduced as a contest-shape
    # artificial input, T=4000. Color0/targets zero; the tiny graph is the first 5 ops.
    open_={(0,1)}
    if with_nonintegral:open_.add((1,2))
    lines=[]
    for r in range(N):
        lines.append(" ".join(str(int((point(r,c),point(r,c+1)) not in open_)) for c in range(N-1)))
    lines.extend([" ".join(["1"]*N)]*(N-1))
    lines.extend(("1 0 0 0","4 0 0 0 1","4 0 0 0 1","2 0 0","4 0 1 0 2"))
    lines.extend(["1 1 0 0","2 1 0"]*999)
    return ("\n".join(lines)+"\n").encode("ascii")


def old_volume_enclosure():
    # Absolute volume-only subtrace of old q20cert for the 2-cell witness.
    down=lambda a: nextafter(a,-inf)
    up=lambda a: nextafter(a,inf)
    half=down(.5),up(.5)
    merged=down(half[0]+half[0]),up(half[1]+half[1])
    assert merged[0]>=1-1e-6
    dry=max(0.,down(merged[0]-1.)),max(0.,up(merged[1]-1.))
    assert dry[0]==0 and dry[1]>0
    return dict(halves=[x.hex() for x in half],merged=[x.hex() for x in merged],
                after_serve=[x.hex() for x in dry],unchanged_join_with_zero=True)


def frozen_v1_volume_only(raw, K, T):
    """The old proof's scalar R arithmetic only, not the official float program."""
    dry=(0.,0.);one=(1.,1.)
    down=lambda x: nextafter(x,-inf)
    up=lambda x: nextafter(x,inf)
    def outer(a,b):
        return down(a),up(b)
    def plus(a,b):
        if a==dry:return b
        if b==dry:return a
        return outer(a[0]+b[0],a[1]+b[1])
    def minus(a,b):
        if b==dry:return a
        if a[0]==a[1]==b[0]==b[1]:return dry
        return outer(a[0]-b[1],a[1]-b[0])
    def part(a,c,d):
        if a==dry:return dry
        p=a if c==1 else outer(a[0]*c,a[1]*c)
        return p if d==1 else outer(p[0]/d,p[1]/d)
    def mix_fail(a,b):
        l,h=plus(a,b)
        return h>0 and l<=0
    def view(v):
        return [x.hex() for x in v]
    graph=IntegerBoard(raw,K,T)
    vol={i:dry for i in graph.members}
    for j,cmd in enumerate(graph.commands,1):
        op,r,c,*p=map(int,cmd.split())
        a=point(r,c);A=graph.comp[a]
        av=vol[A]
        if op==1:
            cap=float(len(graph.members[A]))
            room=minus((cap,cap),av)
            if room[1]<=1:g=room
            elif room[0]>1:g=one
            else:g=(room[0],1.)
            if mix_fail(av,g):
                return dict(op=j,kind="pour",failure="tiny-volume",a=view(av),b=view(g))
            if room[1]<=1:vol[A]=(cap,cap)
            elif room[0]>1:vol[A]=plus(av,one)
            else:
                x=plus(av,one)
                vol[A]=(min(x[0],cap),max(x[1],cap))
        elif op in (2,3):
            if op==2 and av[0]<1-1e-6:
                return dict(op=j,kind="serve",failure="tolerance",a=view(av))
            l,h=minus(av,one)
            vol[A]=(max(0.,l),max(0.,h))
        else:
            assert op==4
            b=point(*p);B=graph.comp[b];bv=vol[B]
            if A!=B:
                if mix_fail(av,bv):
                    return dict(op=j,kind="merge",failure="tiny-volume",a=view(av),b=view(bv),
                                record=cmd)
                graph.toggle(a,b,j)
                del vol[A];del vol[B]
                vol[graph.comp[a]]=plus(av,bv)
            else:
                graph.toggle(a,b,j)
                if graph.comp[a]!=graph.comp[b]:
                    del vol[A]
                    L,R=graph.comp[a],graph.comp[b]
                    c1,c2=len(graph.members[L]),len(graph.members[R])
                    vol[L]=part(av,c1,c1+c2)
                    vol[R]=part(av,c2,c1+c2)
    return dict(failure=None)


def compare_saved(art,timed):
    C=[(0,0,0),(100000,0,0),(0,100000,0),(0,0,100000)]
    Y=[(50000,35000,0),(30000,50000,0),(65000,0,25000),
       (5000,45000,0),(0,0,100000),(50000,30000,0)]
    proof={}
    proof["dry_witness"]=exact_replay(witness(),C,[C[0]]*1000,4000,10)
    proof["old_witness_interval"]=old_volume_enclosure()
    proof["old_witness_first_reject"]=frozen_v1_volume_only(witness(),len(C),4000)
    assert proof["old_witness_first_reject"]["op"]==5
    for raw, cap, why in ((witness(True),4000,"split not integral in 1/20 units"),
                          (witness(),2002,"operation cap")):
        try:
            exact_replay(raw,C,[C[0]]*1000,cap,10)
        except Reject as e:
            assert str(e)==why, e
        else:
            raise ValueError("negative witness unexpectedly supported")
    proof["negative_witnesses"]=2
    src=art.read_bytes()
    require(sha256(src).hexdigest()=="fc1ba3687b124dcb27afbd305ded21d85d53e09371b77060f28bbb7efbf8264f",
            "synthetic safety file changed")
    tail=src.split(b"BOARD ok complete ",1)[1]
    _, data=tail.split(b"\n",1)
    data=data.removesuffix(b"END ok\n")
    assert data.endswith(b"\n")
    proof["existing_mixed6"]=exact_replay(data,C,Y,1000,120)
    proof["existing_mixed6_old_volume"]=frozen_v1_volume_only(data,len(C),1000)
    actual=json.loads((timed/"summary.json").read_bytes())
    items=[]
    for i,z in enumerate(actual["rows"]):
        if not z["whole_complete"]:continue
        name,context,arm=(z[k] for k in ("id","context","arm"))
        raw=(timed/"probes"/f"{i:02d}-{name}-{context}-{arm}"/"candidate.out").read_bytes()
        p,y,T,D=parent_input((timed/"old"/name/"fixture/stdout").read_bytes())
        m=exact_replay(raw,p,y,T,D)
        assert (m["O"],m["V"],m["output_sha256"])==(z["candidate_O"],z["candidate_V"],z["candidate_sha"])
        items.append(dict(id=name,arm=arm,context=context,**m))
    proof["already_saved_completed_mono"]=items
    return proof


def main():
    pa=argparse.ArgumentParser()
    pa.add_argument("--previous-safety-out",type=Path,required=True)
    pa.add_argument("--matrix-evidence",type=Path,required=True)
    a=pa.parse_args()
    print(json.dumps(compare_saved(a.previous_safety_out,a.matrix_evidence),sort_keys=True,indent=2))


if __name__=="__main__":
    main()
