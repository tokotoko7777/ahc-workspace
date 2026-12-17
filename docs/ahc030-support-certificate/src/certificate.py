"""Exact integer support-equality intervals under hard dig constraints only."""
from collections import Counter
from dataclasses import dataclass
import itertools,math

def bits(x):
    while x:
        b=x&-x
        yield b.bit_length()-1
        x^=b

class Cap(RuntimeError):pass
@dataclass
class Work:
    limit:int
    used:int=0
    def step(self,n=1):
        if self.used+n>self.limit:raise Cap()
        self.used+=n

@dataclass
class Group:
    fields:list
    target:int
    high:int
    @property
    def wide(self):return self.target|self.high
    def accept(self,x):return ((self.wide-x)&self.high)==self.high

@dataclass
class Hard:
    fields:list
    observations:dict
    groups:list

def prepare(fields,observations):
    F=[list(v) for v in fields];m=len(F);obs=dict(observations)
    assert F and all(F) and all(0<=a<=m for a in obs.values())
    while True:
        change=False
        for i,r in sorted(obs.items()):
            b=1<<i
            Ns=[sum(bool(z&b) for z in p) for p in F]
            lo=sum(q==len(v) for q,v in zip(Ns,F,strict=True))
            hi=sum(q>0 for q in Ns)
            assert lo<=r<=hi,'hard digs physically impossible'
            if lo!=hi and (r==lo or r==hi):
                want=r==hi
                for f,k in enumerate(Ns):
                    if 0<k<len(F[f]):
                        F[f]=[z for z in F[f] if bool(z&b)==want];change=True
        if not change:break
    P=list(range(m))
    def root(i):
        while P[i]!=i:
            i=P[i]
        return i
    rows=[]
    for i,r in sorted(obs.items()):
        hit=[sum(bool(z>>i&1) for z in p) for p in F]
        off=sum(q==len(v) for q,v in zip(hit,F,strict=True))
        varying=[f for f,q in enumerate(hit) if 0<q<len(F[f])]
        if not varying:
            assert off==r
            continue
        assert 0<r-off<len(varying)
        for f in varying[1:]:P[root(f)]=root(varying[0])
        rows.append((i,r-off,varying))
    comps={}
    for f in range(m):comps.setdefault(root(f),[]).append(f)
    groups=[]
    shift=(m+1).bit_length()+1
    for k,fs in comps.items():
        asked=[(z,r,set(var)) for z,r,var in rows if root(var[0])==k]
        h=sum(1<<(shift*i+shift-1) for i in range(len(asked)))
        T=sum(r<<(shift*i) for i,(_,r,_) in enumerate(asked))
        packed=[]
        for f in fs:
            pp=[]
            for pos in F[f]:
                x=sum(1<<(shift*i) for i,(z,_,var) in enumerate(asked) if f in var and (pos>>z&1))
                pp.append((x,pos))
            packed.append(pp)
        packed.sort(key=lambda z:(len({a for a,_ in z}),len(z)))
        groups.append(Group(packed,T,h))
    return Hard(F,obs,groups)

def restricted(h,ban,w):
    ans=[]
    for g in h.groups:
        fs=[]
        for v in g.fields:
            w.step(len(v))
            fs.append([(a,b) for a,b in v if not b&ban])
        ans.append(Group(fs,g.target,g.high))
    return Hard([[b for _,b in v] for g in ans for v in g.fields],h.observations,ans)

def count_group(g,w,build=False,ban=0):
    games=[]
    for v in g.fields:
        w.step(len(v));gg={}
        for a,b in v:
            if b&ban:continue
            k=gg.get(a)
            if k is None:gg[a]=[1,b]
            else:
                k[0]+=1
                k[1]=min(k[1],b)
        if not gg:return 0,None
        games.append(gg)
    D={0:1};before=[]
    for opts in games:
        if build:before.append(D)
        nxt={}
        for p,y in D.items():
            w.step(len(opts))
            for d,(q,_) in opts.items():
                t=p+d
                if g.accept(t):
                    nxt[t]=nxt.get(t,0)+q*y
        D=nxt
        if not D:return 0,None
    den=D.get(g.target,0)
    if not build or not den:return den,None
    T=g.target;sup=0
    for D,o in zip(reversed(before),reversed(games),strict=True):
        w.step(len(o));options=[]
        for a,(num,cells) in o.items():
            if a<=T and (T-a) in D:
                # Equality of packed state must also be digitwise with no borrow.
                if ((g.high+T-a)&g.high)==g.high:
                    options.append((num*D[T-a],-a,-cells))
        assert options
        _,a,b=max(options);T+=a;sup|=-b
    assert T==0
    return den,sup

def denominator(h,w):
    num=1;S=0
    for g in h.groups:
        z,Y=count_group(g,w,True)
        assert z>0 and Y is not None
        num*=z;S|=Y
    return num,S

def count(h,w,ban=0):
    v=1
    for g in h.groups:
        z,_=count_group(g,w,False,ban)
        v*=z
        if v==0:break
    return v

def required(h,S,reduce=True):
    if any(not d for d in h.fields):return []
    must=sum(1<<i for i,v in h.observations.items() if v>0)
    for f in h.fields:must|=and_of(f)
    rem=list(bits(S&~must))
    if not reduce:return rem
    cov={}
    for i in rem:
        a=0
        for j,z in enumerate(itertools.chain.from_iterable(h.fields)):
            if (z>>i)&1:a|=1<<j
        if a in cov:continue
        cov[a]=i
    minimal=[]
    for a,i in sorted(cov.items(),key=lambda x:(x[0].bit_count(),x[1])):
        if any((a&b)==b for b,_ in minimal):continue
        minimal.append((a,i))
    return sorted(i for a,i in minimal)

def and_of(a):
    p=a[0]
    for z in a[1:]:p&=z
    return p

def inclusion(h,N,req,w,degree=3,group_counts=None):
    if N==0:return 0,0,[0],0
    ans=N;history=[N]
    lo=0;hi=N
    completed=0
    if not req:return N,N,history,0
    cache=[]
    group_may=[]
    if group_counts is None:
        group_counts=[count_group(g,w)[0] for g in h.groups]
    assert math.prod(group_counts)==N
    for j,(g,base) in enumerate(zip(h.groups,group_counts,strict=True)):
        cache.append({0:base})
        m=0
        for f in g.fields:
            for _,p in f:m|=p
        group_may.append(m)
    for k in range(1,min(degree,len(req))+1):
        S=0
        try:
            for t in itertools.combinations(req,k):
                w.step()
                ban=sum(1<<j for j in t)
                nn=1
                for g,cache_g,may in zip(h.groups,cache,group_may,strict=True):
                    w.step()
                    eff=ban&may
                    if eff not in cache_g:
                        r,_=count_group(g,w,ban=eff);cache_g[eff]=r
                    nn*=cache_g[eff]
                    if nn==0:break
                S+=nn
        except Cap:
            break
        ans+=(-1 if k&1 else 1)*S
        history.append(ans);completed=k
        if k==len(req):
            assert lo<=ans<=hi
            lo=hi=ans
        elif k&1:lo=max(lo,ans)
        else:hi=min(hi,ans)
        assert lo<=hi
        if lo==hi:break
    return lo,hi,history,completed

def count_or(h,N,req,w):
    if not N or not req:return N,N
    target=sum(1<<x for x in req)
    try:
        joint={0:1}
        for g in h.groups:
            D={(0,0):1}
            for xs in g.fields:
                w.step(len(xs));group=Counter((a,b&target) for a,b in xs)
                nxt={}
                for (p,o),n in D.items():
                    w.step(len(group))
                    for (a,b),z in group.items():
                        s=p+a
                        if not g.accept(s):continue
                        q=(s,o|b)
                        nxt[q]=nxt.get(q,0)+n*z
                D=nxt
            C={o:w for (s,o),w in D.items() if s==g.target}
            nxt={}
            for a,y in joint.items():
                w.step(len(C))
                for b,z in C.items():
                    s=a|b
                    nxt[s]=nxt.get(s,0)+y*z
            joint=nxt
        value=joint.get(target,0)
        assert sum(joint.values())==N
        return value,value
    except Cap:
        return 0,N

def count_dfs(h,N,req,w):
    if not N or not req:return N,N
    target=sum(1<<x for x in req)
    good=bad=0
    def walk(j,u,t,s):
        nonlocal good,bad
        if j==len(h.groups):
            assert u==t==0
            w.step()
            if s==target:good+=1
            else:bad+=1
            return
        g=h.groups[j]
        if u==len(g.fields):
            if t==g.target:walk(j+1,0,0,s)
            return
        for a,b in g.fields[u]:
            w.step()
            d=t+a
            if g.accept(d):walk(j,u+1,d,s|b&target)
    try:walk(0,0,0,0)
    except Cap:pass
    return good,N-bad

def brute(fields,observations,S):
    answers=Counter()
    for w in itertools.product(*fields):
        if not all(sum(q>>i&1 for q in w)==r for i,r in observations.items()):continue
        s=0
        for q in w:s|=q
        answers[s]+=1
    den=sum(answers.values())
    return den,sum(q for p,q in answers.items() if not p&~S),answers[S],answers

def parse(data):
    lines=data.decode().splitlines()
    n,m,e=lines[0].split();n,m=int(n),int(m)
    fields=[]
    for g in lines[1:1+m]:
        d,*q=map(int,g.split());assert len(q)==d*2
        xy=list(zip(q[::2],q[1::2],strict=True))
        ymax=max(a for a,b in xy);xmax=max(b for a,b in xy)
        fields.append([sum(1<<((dy+y)*n+dx+x) for y,x in xy)
            for dy in range(n-ymax) for dx in range(n-xmax)])
    ns=int(lines[1+m]);o=[tuple(map(int,r.split())) for r in lines[2+m:]]
    assert len(o)==ns and len({i for i,r in o})==ns
    assert all(0<=i<n*n and 0<=r<=m for i,r in o)
    return fields,o,int(n),int(m),e
