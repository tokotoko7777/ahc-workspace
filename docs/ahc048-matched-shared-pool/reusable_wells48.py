#!/usr/bin/env python3
"""Exact tiny AHC048 witnesses for sparse lot pooling and geometric dose modules."""
import argparse
import hashlib
import itertools
import json
import math
from collections import Counter, deque

COLOR = (
    (9600,960,0), (0,9600,960), (0,0,9600), (9600,9600,0),
    (48000,38400,28800), (28800,48000,38400), (38400,28800,48000),
)
N=20
D=100
K=len(COLOR)

def edge(a,b):
    assert sum(abs(x-y) for x,y in zip(a,b))==1
    return tuple(sorted((a,b)))

def near(a):
    i,j=a
    for b in ((i-1,j),(i+1,j),(i,j-1),(i,j+1)):
        if 0<=b[0]<N and 0<=b[1]<N:
            yield b

def rounding_bounds(squares,q,scale=10**6):
    """Exact bounds on half-up of sum(sqrt(squares))/(10*q), not f64."""
    assert q>0 and scale>0
    least=extra=0
    for a in squares:
        assert a>=0
        s=a*scale*scale
        z=math.isqrt(s)
        least+=z;extra+=int(z*z!=s)
    den=10*q*scale
    lo=(2*least+den)//(2*den)
    hi=lo if not extra else (2*(least+extra)+den-1)//(2*den)
    return lo,hi

def rounding_examples():
    examples=[
        (12,[0,0],0),
        (12,[60*60],1),             # exact half -> higher
        (12,[60*60-1],0),           # just below the same half
        (12,[31*31,31*31],1),       # sum -> 1 but per-delivery rounding -> 0
        (12,[120*120+1],1),         # non-square, interval certified
    ]
    for q,s,w in examples:
        assert rounding_bounds(s,q)==(w,w)
    return [dict(q=q,squares=s,rounded=w) for q,s,w in examples]

def mix_target(q,recipe):
    nums=[sum(units*COLOR[k][i] for k,units in recipe.items()) for i in range(3)]
    assert sum(recipe.values())==q and all(x%q==0 for x in nums)
    return tuple(x//q for x in nums)

def zeros():return (0,)*K

class ExactReplay:
    """Independent geometry/state, integer paint mass-by-tube, no tolerance."""
    def __init__(self,q,opening):
        self.q=q;self.open=set(opening)
        self.adj={v:set() for v in itertools.product(range(N),repeat=2)}
        for a,b in self.open:self.adj[a].add(b);self.adj[b].add(a)
        self.comps,self.id=self.components()
        self.paint=[zeros() for _ in self.comps]
        self.v=self.removed=self.max_components=0
        self.delivered=[]
        self.count=Counter()
    def components(self):
        seen={}
        all_comp=[]
        for u in self.adj:
            if u in seen:continue
            comp=[u];seen[u]=len(all_comp)
            for x in comp:
                for y in self.adj[x]:
                    if y not in seen:seen[y]=seen[u];comp.append(y)
            all_comp.append(comp)
        return all_comp,seen
    def toggle(self,a,b):
        ab=edge(a,b)
        if ab in self.open:
            self.open.remove(ab);self.adj[a].remove(b);self.adj[b].remove(a)
        else:
            self.open.add(ab);self.adj[a].add(b);self.adj[b].add(a)
        new,ids=self.components()
        result=[[0]*K for _ in new]
        # Transport fractions by old-component/new-component overlap. Works
        # even with cycles, accidental joins and splits away from a used door.
        for c,old in zip(self.comps,self.paint):
            if not any(old):continue
            counts=Counter(ids[x] for x in c)
            for w,j in counts.items():
                for k,v in enumerate(old):
                    num=v*j;assert num%len(c)==0,('non-integer split',a,b)
                    result[w][k]+=num//len(c)
        self.comps,self.id,self.paint=new,ids,[tuple(x) for x in result]
    def apply(self,act):
        typ,i,j,*vals=act;a=(i,j)
        assert a in self.adj
        self.count[typ]+=1
        if typ==4:self.toggle(a,tuple(vals))
        else:
            v=self.id[a]; vol=sum(self.paint[v])
            if typ==1:
                self.v+=1
                assert len(vals)==1 and 0<=vals[0]<K
                b=list(self.paint[v]);b[vals[0]]+=self.q
                assert sum(b)<=len(self.comps[v])*self.q
                self.paint[v]=tuple(b)
            elif typ==2:
                assert vol==self.q,('delivery not exactly one gram',act,vol)
                self.delivered.append(self.paint[v])
                self.paint[v]=zeros()
            elif typ==3:
                assert vol<=self.q
                self.removed+=vol
                self.paint[v]=zeros()
            else:raise AssertionError(act)
        assert all(sum(p)<=self.q*len(c) for p,c in zip(self.paint,self.comps))
        assert sum(sum(p) for p in self.paint)==self.q*(self.v-len(self.delivered))-self.removed
    def quantity_at(self,x):
        return self.paint[self.id[x]]
    def size_at(self,x):
        return len(self.comps[self.id[x]])

class Fixture:
    def __init__(self,q,collector):
        self.q=q;self.collector=collector;self.open=set()
        self.actions=[];self.targets=[];self.requests=[];self.events={}
        self.counters=Counter()
    def wall(self,a,b):self.actions.append((4,*a,*b))
    def add(self,a,k):self.actions.append((1,*a,k))
    def discard(self,a):self.actions.append((3,*a))
    def serve(self,recipe):
        self.targets.append(mix_target(self.q,recipe))
        self.requests.append(tuple(recipe.get(k,0) for k in range(K)))
        self.actions.append((2,*self.collector))
    def guard(self,conditions):
        # (position, expected vector, component size or None). Before the next
        # action, validate physically exact quantities and explicitly isolated ports.
        self.events.setdefault(len(self.actions),[]).extend(conditions)
    def check(self):
        J=ExactReplay(self.q,self.open)
        def check_event(k):
            for x,vec,unknown_size in self.events.get(k,[]):
                assert J.quantity_at(x)==vec,('bad topology or aliquot',k,x,vec,J.quantity_at(x))
                if unknown_size is not None:assert J.size_at(x)==unknown_size
        check_event(0)
        for k,a in enumerate(self.actions,1):
            J.apply(a);check_event(k)
        assert J.delivered==self.requests
        squares=[sum((sum(v[k]*COLOR[k][i] for k in range(K))-self.q*goal[i])**2
                     for i in range(3)) for v,goal in zip(J.delivered,self.targets)]
        assert not any(squares)
        lo,hi=rounding_bounds(squares,self.q);assert lo==hi==0
        E=0.
        return dict(q=self.q,deliveries=len(J.delivered),ops=len(self.actions),V=J.v,
            D=D,removal_units=J.removed,end_units=sum(sum(p) for p in J.paint),
            E=E,score=1+D*(J.v-len(J.delivered)),counters=self.counters,
            count=J.count,checkpoints=sum(len(x) for x in self.events.values()))
    def text(self):
        base=f'{N} {K} {len(self.targets)} 4000 {D}'
        def cfmt(row):return ' '.join(f'{v//100000}.{v%100000:05d}' for v in row)
        inp='\n'.join([base,*map(cfmt,COLOR),*map(cfmt,self.targets)])+'\n'
        horiz=[' '.join('0' if edge((i,j),(i,j+1)) in self.open else '1'
                         for j in range(N-1)) for i in range(N)]
        vert=[' '.join('0' if edge((i,j),(i+1,j)) in self.open else '1'
                        for j in range(N)) for i in range(N-1)]
        o='\n'.join([*horiz,*vert,*(' '.join(map(str,a)) for a in self.actions)])+'\n'
        return inp,o

def painted(k,v):
    return tuple(v if i==k else 0 for i in range(K))

class Tile:
    """Example d=5 uses a 4x8 room, shared collector teeth and two split chains."""
    def __init__(self,f,r,c,d):
        self.f=f;self.d=d;self.r=r;self.c=c
        self.used=0;self.live={}
        self.front=[None,None]
        self.root=[(r+1,c+x) for x in range(3)]
        self.rails=[edge(self.root[i],self.root[i+1]) for i in range(2)]
        f.open.update(self.rails)
        graph=[((r,c+x),(r,c+x+1)) for x in range(3)]
        graph += [((r+d+2,c+x),(r+d+2,c+x+1)) for x in range(3)]
        graph += [((r+y,c+3),(r+y+1,c+3)) for y in range(d+2)]
        graph += [((r+y,c+1),(r+y+1,c+1)) for y in range(2,d+2)]
        f.open.update(edge(a,b) for a,b in graph)
        self.side=[[ (r+1+i,c+k) for i in range(d+1)] for k in (0,2)]
        self.port={u:(r,u[1]) for u in self.root}
        self.port.update({u:(u[0],u[1]+1) for rail in self.side for u in rail[1:]})
        assert len(self.port)==2*d+3
    def g(self,live_only=False):
        for a in self.live if live_only else self.port:
            self.f.guard([(a,painted(self.k,self.live.get(a,0)),1)])
    def fill(self,k):
        assert not self.live
        f=self.f
        assert f.q==3*(1<<self.d)
        if self.used:
            for a,b in self.rails:f.wall(a,b)
            f.counters['reuse']+=1
        self.used+=1;self.k=k
        f.guard([(self.root[1],zeros(),3)])
        f.add(self.root[1],k)
        f.guard([(self.root[1],painted(k,f.q),3)])
        for a,b in self.rails:f.wall(a,b)
        self.live={a:1<<self.d for a in self.root}
        self.front=[0,0];self.g()
    def extend(self,b):
        p=self.front[b]
        assert p is not None and p<self.d
        x,y=self.side[b][p:p+2]
        w=self.live[x]
        assert w%2==0 and y not in self.live
        self.f.wall(x,y)
        self.f.guard([(x,painted(self.k,w),2),(y,painted(self.k,w),2)])
        self.f.wall(x,y)
        self.live[x]=self.live[y]=w//2
        self.front[b]=p+1;self.f.counters['splits']+=1
        self.g()
    def depth(self,b,want):
        assert self.front[b] is not None
        while self.front[b]<want:self.extend(b)
    def remaining(self):return sorted(self.live)
    def consume(self,ps):
        L=[]
        for x in ps:
            if x not in self.live:raise AssertionError(('no fragment',x,self.live))
            L.append((x,self.port[x],self.k,self.live.pop(x)))
            for b,p in enumerate(self.front):
                if p is not None and x==self.side[b][p]:
                    self.front[b]=None
        return L
    def pick(self,v):
        paths={0:()}
        for x,k in sorted(self.live.items()):
            for a,b in list(paths.items()):
                if a+k not in paths:paths[a+k]=(*b,x)
        return paths[v]
    def throw_all(self):
        for a in self.remaining():
            self.f.discard(a)
            self.f.counters['discard_fragments']+=1
            self.f.guard([(a,zeros(),1)])
        self.live={};self.front=[None,None]

def show_dyadic(f,banks,recipe,choices):
    got=[0]*K
    doors=[]
    for b,ps in choices:
        for a,w,k,v in b.consume(ps):
            doors.append((a,w));got[k]+=v
            f.wall(a,w)
            f.guard([(f.collector,tuple(got),None)])
            # All still-stocked cells must remain isolated, even diagonally
            # across an adjacent module, after every selected opening.
            for bank in banks:
                if bank.live:bank.g(True)
    f.counters['served_fragments']+=len(doors)
    assert tuple(got)==tuple(recipe.get(k,0) for k in range(K))
    f.serve(recipe)
    f.guard([(f.collector,zeros(),None)])
    for ab in doors:f.wall(*ab)
    for bank in banks:
        if bank.used:bank.g()

def tiles(d):
    q=3<<d;h=d+3;f=Fixture(q,(0,3))
    B={}
    rmax=N//h;cmax=N//4
    for iy in range(rmax):
        for ix in range(cmax):B[iy,ix]=Tile(f,iy*h,4*ix,d)
    for (iy,ix),b in B.items():
        if ix: f.open.add(edge((b.r,b.c-1),(b.r,b.c)))
        if iy: f.open.add(edge((b.r-1,b.c+3),(b.r,b.c+3)))
    return f,list(B.values())

def long_touch():
    d=5;f,bank=tiles(d);q=f.q
    assert len(bank)==10
    for i,t in enumerate(bank):
        t.fill(i%K);t.depth(0,d);t.depth(1,d)
    # Deliver across the extreme tile rows while other prepared bottles remain set.
    for i,j in ((0,9),(1,7),(2,8),(3,6),(4,5)):
        a,b=bank[i],bank[j]
        # All these paired colors differ.
        assert a.k!=b.k
        p=17+11*i
        for w in (p,q-p):
            show_dyadic(f,bank,{a.k:w,b.k:q-w},
                        [(a,a.pick(w)),(b,b.pick(q-w))])
    a,b=bank[0],bank[-1];a.fill(2);b.fill(5);a.depth(0,d);a.depth(1,d);b.depth(0,d);b.depth(1,d)
    for w in (73,23):
        show_dyadic(f,bank,{a.k:w,b.k:q-w},[(a,a.pick(w)),(b,b.pick(q-w))])
    assert all(not t.live for t in bank)
    return f

def use_recipe(mode):
    """Same demand sequence and physics for lazy, full-retained and fresh-discard."""
    f,B=tiles(5);a,b,c=B[0],B[-1],B[5]
    q=f.q
    def full(x):
        x.depth(0,5);x.depth(1,5)
    R=[{0:8,1:88},{0:4,1:92},{0:84,1:12}]
    if mode=='fresh-discard':
        for recipe in R:
            a.fill(0);b.fill(1);full(a);full(b)
            show_dyadic(f,B,recipe,[(a,a.pick(recipe[0])),(b,b.pick(recipe[1]))])
            a.throw_all();b.throw_all()
        return f
    a.fill(0);b.fill(1)
    if mode=='full-retained':full(a);full(b)
    else:a.depth(0,2);b.depth(0,2)
    # Take the same color-unit mass from the SAME abstract lot per target.
    AB=lambda y,side=0:y.side[side]
    show_dyadic(f,B,R[0],[(a,[AB(a)[1]]),(b,
                [b.root[1],*([b.root[2]] if mode=='lazy-retained' else AB(b,1)),*AB(b)[:2]])])
    assert sum(b.live.values())==8 and sum(a.live.values())==88
    c.fill(1)
    if mode=='full-retained':full(c)
    else:a.depth(0,3);c.depth(0,3)
    show_dyadic(f,B,R[1],[(a,[AB(a)[2]]),(b,b.remaining()),
                (c,[c.root[1],*([c.root[2]] if mode=='lazy-retained' else AB(c,1)),AB(c)[0],AB(c)[2]])])
    assert not b.live and sum(c.live.values())==12 and sum(a.live.values())==84
    show_dyadic(f,B,R[2],[(a,a.remaining()),(c,c.remaining())])
    assert not a.live and not c.live
    return f

def geometry_a():
    q=4;f=Fixture(q,(0,0))
    f.open.update(edge((i,0),(i+1,0)) for i in range(3))
    f.open.update(edge((i,x),(i,x+1)) for i in range(4) for x in range(1,q))
    recipe=[{0:3,1:1},{0:2,2:2},{0:3,1:1},{1:2,2:2},{3:2,4:2},{3:2,4:2}]
    active={};opened=set();peaks=[]
    def alloc(k,pending):
        free=sorted(set(range(4))-{i for i,p,r in active.values()}-{i for i,p,r in pending.values()})
        assert free
        i=free[0]
        if i in opened:
            f.wall((i,0),(i,1));f.counters['reuse']+=1
        opened.add(i);f.add((i,1),k)
        f.guard([((i,1),painted(k,q),q)])
        return i,0,q
    for R in recipe:
        pending={};got=[0]*K
        for k,v in R.items():
            if k not in active or v>active[k][2]:pending[k]=alloc(k,pending)
        peak=len(active)+len(pending)
        for k,v in R.items():
            while v:
                if k not in active:active[k]=pending.pop(k)
                i,p,r=active[k];use=min(v,r)
                if use<r:
                    f.wall((i,p+use),(i,p+use+1))
                f.wall((i,p),(i,p+1))
                got[k]+=use;v-=use
                f.guard([(f.collector,tuple(got),None)])
                f.counters['chunks']+=1
                if use<r:active[k]=(i,p+use,r-use)
                else:
                    del active[k];f.counters['depleted']+=1
        assert not pending
        f.serve(R);f.guard([(f.collector,zeros(),None)])
        peaks.append((peak,len(active)))
    assert not active
    return f,peaks

def dyadic(q_depth):
    return tuple(sorted([1<<q_depth]+2*([1<<(q_depth-j-1) for j in range(q_depth)]+[1])))

def options(multiset,w):
    return {tuple(y for i,y in enumerate(multiset) if not mask>>i&1)
            for mask in range(1<<len(multiset)) if
            sum(y for i,y in enumerate(multiset) if mask>>i&1)==w}

def burst_counter():
    fresh={}
    for d in range(9):
        w=dyadic(d);q=3<<d
        bits=1
        for v in w:bits|=bits<<v
        assert bits==(1<<(q+1))-1
        fresh[d]={'q':q,'slots':len(w),'exact_fresh_amounts':q+1}
    failures={}
    for d in (1,2):
        w=dyadic(d);q=sum(w)
        states={w};demands=(1,)*5 if d==1 else (3,3,3)
        layers=[sorted(states)]
        for x in demands:
            states={y for p in states for y in options(p,x)}
            layers.append(sorted(states))
        assert layers[-2] and not layers[-1] and sum(demands)<q
        failures[d]={'q':q,'demands':demands,'residual_multisets_by_step':layers}
    return dict(first_subsets=fresh,chronological_failures=failures)

def trial(name):
    if name=='pool':
        f,extra=geometry_a(); result=f.check();result['peak_and_ongoing']=extra
        n=result['V'];cnt=result['counters']
        assert result['ops']==result['deliveries']+n+cnt['reuse']+2*cnt['chunks']-cnt['depleted']
    else:
        f=long_touch() if name=='ten-tiles' else use_recipe(name)
        result=f.check();n=result['V'];cnt=result['counters']
        assert result['ops']==result['deliveries']+3*n+2*cnt['reuse']+2*cnt['splits']+2*cnt['served_fragments']+cnt['discard_fragments']
    return f,result

def main():
    p=argparse.ArgumentParser(description=__doc__)
    names=('pool','ten-tiles','lazy-retained','full-retained','fresh-discard')
    p.add_argument('--emit',choices=names)
    p.add_argument('--kind',choices=('input','output'),default='output')
    a=p.parse_args()
    if a.emit:
        f,z=trial(a.emit)
        print(f.text()[a.kind=='output'],end='')
    else:
        R={}
        for name in names:
            f,z=trial(name);R[name]=z
            for text,k in zip(f.text(),('input','output')):
                z[k+'_sha256']=hashlib.sha256(text.encode()).hexdigest()
        print(json.dumps(dict(fixtures=R,rounding_examples=rounding_examples(),**burst_counter()),indent=2))
if __name__=='__main__':main()
