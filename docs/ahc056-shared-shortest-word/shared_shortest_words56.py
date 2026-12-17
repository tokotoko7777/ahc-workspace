#!/usr/bin/env python3
"""AHC056 exact synchronized shortest-word research, fixed-work only."""
import argparse,collections,itertools,json,math
from pathlib import Path

LET="UDLRS"
def read_case(path):
    ls=path.read_text().splitlines()
    n,K,T=map(int,ls[0].split())
    v=ls[1:n+1];h=ls[n+1:2*n]
    goals=[r*n+c for r,c in (map(int,x.split()) for x in ls[2*n:])]
    assert len(goals)==K
    graph=[]
    for y in range(n):
        for x in range(n):
            p=y*n+x
            graph.append((p-n if y and h[y-1][x]=='0' else p,
                          p+n if y+1<n and h[y][x]=='0' else p,
                          p-1 if x and v[y][x-1]=='0' else p,
                          p+1 if x+1<n and v[y][x]=='0' else p,p))
    return (n,K,T,goals,graph)

def parse_output(txt,n):
    ls=txt.splitlines()
    C,Q,M=map(int,ls[0].split())
    t=[int(x) for r in ls[1:1+n] for x in r.split()]
    assert len(t)==n*n and len(ls)==n+1+M and all(0<=x<C for x in t)
    a={}
    for r in ls[n+1:]:
        i,j,w,s,d=r.split()
        u=(int(i),int(j))
        assert u not in a and 0<=u[0]<C and 0<=u[1]<Q
        w,s=int(w),int(s)
        assert 0<=w<C and 0<=s<Q
        a[u]=(w,s,LET.index(d))
    return C,Q,t,a

def run(case,prog):
    n,K,T,goals,G=case
    C,Q,init,R=prog
    assert len(R)<=T and C>0 and Q>0 and len(init)==n*n
    TAPE=init.copy()
    i,p,s=1,goals[0],0
    trace=[]
    while i<K and len(trace)<T:
        key=(TAPE[p],s)
        if key not in R:break
        a,q,d=R[key]
        r=G[p][d]
        trace.append((p,r,key[0],s,a,q,d))
        TAPE[p]=a
        p,s=r,q
        if p==goals[i]:i+=1
    assert i==K
    return trace


import functools, bisect, hashlib, random
from dataclasses import dataclass

LO,HI=3,16

def distance(G,end):
    d=[-1]*len(G);d[end]=0;q=collections.deque([end])
    while q:
        p=q.popleft()
        for r in G[p][:4]:
            if d[r]<0:d[r]=d[p]+1;q.append(r)
    return d

@dataclass
class Segment:
    l:int
    r:int
    start:int
    end:int
    q0:int
    q1:int
    word:tuple
    old:tuple
    D:tuple
    sup:frozenset
    signature:tuple

def mkseg(n,G,trace,l,r,dist):
    u,v=trace[l][0],trace[r-1][1]
    h=r-l; du,dv=dist(u),dist(v)
    assert dv[u]==h
    m=tuple(sum(1<<i for i,w in enumerate(G[p][:4]) if w!=p and dv[w]==dv[p]-1)
            if du[p]>=0 and dv[p]>0 and du[p]+dv[p]==h else 0 for p in range(len(G)))
    s=frozenset(p for p,mask in enumerate(m) if mask)
    return Segment(l,r,u,v,trace[l][3],trace[r-1][5],tuple(x[-1] for x in trace[l:r]),
                   tuple(x[0] for x in trace[l:r]),m,s,(h,v//n-u//n,v%n-u%n))

def segments(case,trace):
    n,_,_,goals,G=case
    @functools.lru_cache(None)
    def ds(p):return distance(G,p)
    s=[];l=0
    for target in goals[1:]:
        r=l+1
        while trace[r-1][1]!=target:r+=1
        assert r-l==ds(target)[trace[l][0]] and all(z[0]!=z[1] for z in trace[l:r])
        if LO<=r-l<=HI:s.append(mkseg(n,G,trace,l,r,ds))
        l=r
    assert l==len(trace)
    return s

def mask_dirs(mask):
    while mask:
        b=mask&-mask;mask^=b
        yield b.bit_length()-1

def geometry(G,A,B):
    h=A.r-A.l
    @functools.lru_cache(None)
    def solve(p,q,t):
        if t==h:
            assert (p,q)==(A.end,B.end)
            return (1,0,0,0)
        out=[0]*4
        for d in mask_dirs(A.D[p]&B.D[q]):
            delta=(d!=A.word[t])+2*(d!=B.word[t])
            for m,n in enumerate(solve(G[p][d],G[q][d],t+1)):
                out[m|delta]+=n
        return tuple(out)
    return solve(A.start,B.start,0)

def translate(G,seg,w):
    v=seg.start; ps=[]
    for d in w:
        if not seg.D[v]>>d&1:return None
        ps.append(v);v=G[v][d]
    assert v==seg.end
    return tuple(ps)

class Exterior:
    def __init__(self,n,trace):
        self.trace=trace
        self.when=[[] for _ in range(n*n)]
        for i,z in enumerate(trace):self.when[z[0]].append(i)
    def of(self,seg):
        out={}
        need=[-1]*(seg.r-seg.l)
        for p in seg.sup:
            times=self.when[p]
            i=bisect.bisect_left(times,seg.l);j=bisect.bisect_left(times,seg.r)
            out[p]=(self.trace[times[i-1]][4] if i else -1,
                    self.trace[times[j]][2] if j<len(times) else -1)
        for t,p in enumerate(seg.old):
            before,after=out[p]
            if before>=0 and after>=0 and before!=after:need[t]=p
        return out,tuple(need)


def tape_words(G,A,B,EA,EB,mode):
    # Exact when the two possible departure supports are disjoint, with states/rules relaxed.
    c1,n1=EA;c2,n2=EB;h=A.r-A.l
    @functools.lru_cache(None)
    def step(p,q,t):
        if t==h:return (1,0,0,0)
        if (n1[t]>=0 and p!=n1[t]) or (n2[t]>=0 and q!=n2[t]):return (0,0,0,0)
        tie=mode=='all' or mode=='inside' and 0<t<h-1
        if tie and any(x>=0 and y>=0 and x!=y for x,y in zip(c1[p],c2[q])):
            return (0,0,0,0)
        dlt=[0]*4
        for d in mask_dirs(A.D[p]&B.D[q]):
            m=(d!=A.word[t])+2*(d!=B.word[t])
            for i,v in enumerate(step(G[p][d],G[q][d],t+1)):dlt[i|m]+=v
        return tuple(dlt)
    return step(A.start,B.start,0)

def assess(init,seg,ext,T,P):
    # T are exact (read,state,paint,next,dir) rules, P are their distinct departure cells.
    cx,_=ext
    if len(set(P))!=len(P):raise AssertionError('a shortest segment revisits a cell')
    diff={}
    for p,z in zip(P,T):
        c,_,a,_,_=z
        b,f=cx[p]
        if b>=0 and c!=b:return 'prefix',None
        if f>=0 and a!=f:return 'future',None
        if b<0 and c!=init[p]:diff[p]=c
    visit=set(P)
    for p in seg.old:
        if p in visit:continue
        b,f=cx[p]
        if b>=0 and f>=0 and b!=f:return 'omitted',None
        if b<0 and f>=0 and f!=init[p]:diff[p]=f
    return 'ok',diff

def edges(prog):
    E=collections.defaultdict(list)
    for (c,q),(a,s,d) in sorted(prog[3].items()):
        E[q,d].append((c,q,a,s,d))
    return E

def both(G,E,A,B,EA,EB,adapters,desired):
    if not adapters and (A.q0!=B.q0 or A.q1!=B.q1):return None
    h=A.r-A.l; ca,na=EA; cb,nb=EB
    def ok(rule,allowed):
        c,a=allowed
        return (c<0 or c==rule[0]) and (a<0 or a==rule[2])
    @functools.lru_cache(None)
    def dp(p,b,t,q,changed):
        if t==h:
            assert (p,b)==(A.end,B.end)
            return () if (changed==3 if desired==3 else changed!=0) else None
        if (na[t]>=0 and na[t]!=p) or (nb[t]>=0 and nb[t]!=b):return None
        for d in mask_dirs(A.D[p]&B.D[b]):
            pn,bn=G[p][d],G[b][d]
            ch=changed|((d!=A.word[t])+2*(d!=B.word[t]))
            if adapters and t in (0,h-1):
                ua,ub=(A.q0,B.q0) if t==0 else (q,q)
                cand=((za,zb) for za in E.get((ua,d),()) if ok(za,ca[p])
                              for zb in E.get((ub,d),()) if ok(zb,cb[b])
                              if (za[3]==zb[3] if t==0 else za[3]==A.q1 and zb[3]==B.q1))
            else:
                cand=((z,z) for z in E.get((q,d),()) if ok(z,ca[p]) and ok(z,cb[b])
                      and (t!=h-1 or z[3]==A.q1))
            for za,zb in cand:
                suffix=dp(pn,bn,t+1,za[3],ch)
                if suffix is not None:return ((p,b,za,zb),)+suffix
        return None
    return dp(A.start,B.start,0,A.q0,0)

def consistent_replay(case,prog,old,edits):
    C,Q,ini,R=prog
    nxt=ini.copy(); expect=old.copy();colors={}
    for sg,T,P,changes in edits:
        assert len(T)==len(P)==sg.r-sg.l and len(set(P))==len(P)
        assert all(p not in colors or colors[p]==c for p,c in changes.items())
        colors.update(changes)
        for t,(p,z) in enumerate(zip(P,T)):
            c,q,a,s,d=z
            assert (a,s,d)==R[c,q]
            u=case[4][p][d]
            assert u==(P[t+1] if t+1<len(P) else sg.end)
            expect[sg.l+t]=(p,u,c,q,a,s,d)
        assert T[0][1]==sg.q0 and T[-1][3]==sg.q1
    for p,c in colors.items():nxt[p]=c
    got=run(case,(C,Q,nxt,R))
    assert got==expect
    return dict(edits=len(colors),keys0=len({(z[2],z[3]) for z in old}),
                keys1=len({(z[2],z[3]) for z in got}),steps=len(got))

def replayed(case,prog,trace,A,B,EA,EB,full,ad):
    P=tuple(z[0] for z in full);Q=tuple(z[1] for z in full)
    R=tuple(z[2] for z in full);S=tuple(z[3] for z in full)
    assert len(full)==A.r-A.l and set(P).isdisjoint(Q)
    st,ca=assess(prog[2],A,EA,R,P); tt,cb=assess(prog[2],B,EB,S,Q)
    assert st==tt=='ok'
    assert all((x==y if (not ad or 0<i<len(full)-1) else x[-1]==y[-1])
               for i,(x,y) in enumerate(zip(R,S)))
    sm=consistent_replay(case,prog,trace,[(A,R,P,ca),(B,S,Q,cb)])
    sm.update(A=[A.l,A.r],B=[B.l,B.r],oldA=''.join(LET[d] for d in A.word),
       oldB=''.join(LET[d] for d in B.word),new=''.join(LET[z[-1]] for z in R),
       changedA=tuple(z[-1] for z in R)!=A.word,changedB=tuple(z[-1] for z in S)!=B.word,
       shared=sum(x==y for x,y in zip(R,S)),color_edits=sorted(ca.items()|cb.items()))
    return sm

def live(case,prog):
    G=case[4]
    trace=run(case,prog);S=segments(case,trace)
    ex=Exterior(case[0],trace)
    X={s.l:ex.of(s) for s in S};E=edges(prog)
    group=collections.defaultdict(list)
    for z in S:group[z.signature].append(z)
    c=collections.Counter(); example={}
    for seq in group.values():
      for A,B in itertools.combinations(seq,2):
        c['pairs']+=1
        score=geometry(G,A,B)
        if not sum(score):continue
        c['shared_word']+=1
        c['some_word_changing_both']+=bool(score[3])
        c['original_words_equal']+=A.word==B.word
        if A.word!=B.word:
          for F,T in [(A,B),(B,A)]:
            P=translate(G,T,F.word)
            if P is None:continue
            c['old_word_translates']+=1
            if (F.q0,F.q1)!=(T.q0,T.q1):continue
            c['old_word_state_match']+=1
            rules=tuple(z[2:] for z in trace[F.l:F.r])
            status,col=assess(prog[2],T,X[T.l],rules,P)
            c['old_word_'+status]+=1
            if status=='ok':
                s=consistent_replay(case,prog,trace,[(T,rules,P,col)])
                s.update(src=[F.l,F.r],dst=[T.l,T.r],
                         old=''.join(LET[d] for d in T.word),new=''.join(LET[d] for d in F.word))
                example.setdefault('anchor',s)
        if not A.sup.isdisjoint(B.sup):continue
        c['disjoint_dags']+=1
        if score[3]:c['disjoint_candidates_both']+=1
        if (A.q0,A.q1)==(B.q0,B.q1):c['disjoint_state_match']+=1
        if not any(score[1:]):continue
        for mode in ('none','inside','all'):
            tw=tape_words(G,A,B,X[A.l],X[B.l],mode)
            c['tape_'+mode+'_changed']+=bool(any(tw[1:]))
            c['tape_'+mode+'_both']+=bool(tw[3])
        for kind,ad in [('strict',False),('adapters',True)]:
            full=both(G,E,A,B,X[A.l],X[B.l],ad,3) if score[3] else None
            if full is None:full=both(G,E,A,B,X[A.l],X[B.l],ad,1)
            if full is not None:
                v=replayed(case,prog,trace,A,B,X[A.l],X[B.l],full,ad)
                c[kind+'_valid']+=1
                if v['changedA'] and v['changedB']:c[kind+'_changes_both']+=1
                c[kind+'_shared']+=v['shared']
                c[kind+'_loses_active_keys']+=v['keys0']>v['keys1']
                if kind not in example or (v['changedA'] and v['changedB'] and
                    not(example[kind]['changedA'] and example[kind]['changedB'])):example[kind]=v
    return dict(C=prog[0],Q=prog[1],steps=len(trace),intervals=len(S),groups=len(group),counts=dict(c),
                example=example)

def grid(n,rng=None):
    dx=(-n,n,-1,1)
    G=[[v]*5 for v in range(n*n)]
    for v in range(n*n):
        for d,ok in ((1,v//n<n-1),(3,v%n<n-1)):
            if ok and (rng is None or rng.random()>0.22):
                w=v+dx[d];G[v][d]=w;G[w][d^1]=v
    return G

def units():
    rng=random.Random(0x560D06)
    rng_tape=random.Random(0x56A0E)
    n=5;Go=grid(n)
    a,b,c=0,12,24  # Two 2-by-2 displacement DAGs touch only at A's destination.
    def build(Q):
        init=[0]*(n*n); v=a
        word=(1,1,3,3,3,3,1,1)
        R={(co,q):(rng.randrange(2),rng.randrange(Q),d) for q in range(Q)
            for co,d in enumerate((1,3))}
        for d in word:
            init[v]=int(d==3);v=Go[v][d]
        p=(2,Q,init,R);case=(n,3,10,[a,b,c],Go);trace=run(case,p)
        assert tuple(x[-1] for x in trace)==word
        return case,p,trace
    any_strict=any_adapters=novel_strict=novel_adapters=0
    for i in range(401):
        Q=1 if i==0 else rng.randrange(1,6)
        case,prog,trace=build(Q);A,B=segments(case,trace)
        X=Exterior(n,trace)
        EA,EB=X.of(A),X.of(B)
        E=edges(prog)
        witness={}
        for w in set(itertools.permutations((1,1,3,3))):
            if w==A.word==B.word:continue
            u=prog[2].copy(); desire=[]
            for x in [A,B]:
                for p,d in zip(translate(Go,x,w),w):u[p]=int(d==3)
            out=run(case,(prog[0],Q,u,prog[3]))
            assert len(out)==len(trace) and tuple(z[-1] for z in out)==w*2
            y,z=out[:4],out[4:]
            if y[-1][5]!=A.q1 or z[0][3]!=B.q0 or z[-1][5]!=B.q1:continue
            for ad in (False,True):
                if all(y[t][2:]==z[t][2:] for t in (range(1,3) if ad else range(4))):
                    witness[ad]=True
                    if w!=A.word and w!=B.word:witness[ad,'novel']=True
        for ad in (False,True):
            v=both(Go,E,A,B,EA,EB,ad,1);wn=both(Go,E,A,B,EA,EB,ad,3)
            assert (v is not None)==bool(witness.get(ad))
            assert (wn is not None)==bool(witness.get((ad,'novel')))
            if v:replayed(case,prog,trace,A,B,EA,EB,v,ad)
            if ad:any_adapters+=v is not None;novel_adapters+=wn is not None
            else:any_strict+=v is not None;novel_strict+=wn is not None
        test_tapes=(i % 3 == 0)
        if test_tapes:
            def arbitrary(S):
                z={p:tuple(rng_tape.choice((-1,-1,0,1)) for _ in range(2)) for p in S.sup}
                return z,tuple(p if all(j>=0 for j in z[p]) and z[p][0]!=z[p][1] else -1 for p in S.old)
            U,V=arbitrary(A),arbitrary(B)
            for mode in ('none','inside','all'):
                brute=[0]*4
                for w in set(itertools.permutations((1,1,3,3))):
                    p,q=translate(Go,A,w),translate(Go,B,w)
                    # Brute enumerate common words, check mandatory visited set and per-time equality explicitly.
                    if not set(filter(lambda x:x>=0,U[1])).issubset(p):continue
                    if not set(filter(lambda x:x>=0,V[1])).issubset(q):continue
                    test=tuple(zip(p,q)) if mode=='all' else tuple(zip(p[1:-1],q[1:-1])) if mode=='inside' else ()
                    if any(any(j>=0 and k>=0 and j!=k for j,k in zip(U[0][r],V[0][s])) for r,s in test):continue
                    brute[(w!=A.word)+2*(w!=B.word)]+=1
                assert tuple(brute)==tape_words(Go,A,B,U,V,mode)
        if i==0:
            w=both(Go,E,A,B,EA,EB,False,3)
            assert w is not None
            simple=replayed(case,prog,trace,A,B,EA,EB,w,False)
    compared=nonempty=0
    for _ in range(650):
        G=grid(n,rng)
        dy,dx=rng.choice([(1,2),(2,1),(1,3),(2,2),(3,1),(2,3),(3,2)])
        base=[y*n+x for y in range(n-dy) for x in range(n-dx)]
        z1,z2=rng.sample(base,2);h=dy+dx
        def enumerate_words(q,end):
            ans=[]
            for word in itertools.product(range(4),repeat=h):
                p=q
                for d in word:
                    u=G[p][d]
                    if p==u:break
                    p=u
                else:
                    if p==end:ans.append(word)
            return ans
        k1,k2=z1+dy*n+dx,z2+dy*n+dx
        a,b=enumerate_words(z1,k1),enumerate_words(z2,k2)
        if not a or not b:continue
        @functools.lru_cache(None)
        def ds(p):return distance(G,p)
        def mk(p,w):
            z=[]
            for d in w:
                u=G[p][d];z.append((p,u,0,0,0,0,d));p=u
            return mkseg(n,G,z,0,h,ds)
        x,y=mk(z1,a[0]),mk(z2,b[0])
        ct=[0]*4
        for w in set(a)&set(b):ct[(w!=x.word)+2*(w!=y.word)]+=1
        assert tuple(ct)==geometry(G,x,y)
        compared+=1;nonempty+=sum(ct)>0
    assert compared>100 and nonempty>50
    return dict(exhaustive_geometry_trials=650,reachable_geometry=compared,nonempty=nonempty,
            exhaustive_tape_arms=402,exhaustive_transducer_cases=401,strict=any_strict,strict_novel=novel_strict,
            adapter=any_adapters,adapter_novel=novel_adapters,witness=simple)

def main():
    p=argparse.ArgumentParser()
    p.add_argument('datasets',type=Path)
    p.add_argument('--first',type=int,default=12)
    p.add_argument('--no-unit',action='store_true')
    a=p.parse_args()
    if not a.no_unit: print(json.dumps(dict(synthetic=units()),separators=(',',':')),flush=True)
    for f in sorted((a.datasets/'corridor/in').glob('*.txt'))[:a.first]:
        out=a.datasets/'corridor-fixed'/f'{f.stem}.base.out'
        case=read_case(f)
        prog=parse_output(out.read_text(),case[0])
        print(json.dumps(dict(case=f.stem,input_sha=hashlib.sha256(f.read_bytes()).hexdigest(),
              orig_sha=hashlib.sha256(out.read_bytes()).hexdigest(),**live(case,prog)),
              separators=(',',':')),flush=True)
if __name__=='__main__':main()
