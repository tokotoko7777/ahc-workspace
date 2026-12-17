#!/usr/bin/env python3
"""AHC056 partial state reallocation; preserve color history and physical path."""
import argparse,collections,itertools,json,random
from pathlib import Path
from tile_trace56 import parse_output,read_case,run

def observed(w):
    rows={}
    for t,(c,q,a,nxt,d) in enumerate(w):
        key=(c,q)
        if key not in rows:rows[key]=((a,nxt,d),[t,t+1])
        else:
            sig,b=rows[key];assert sig==(a,nxt,d)
            b[1]=t+1
    return rows

def project(q,keep,kill):
    assert 0<=keep<kill<q
    return [keep if s==kill else s-(s>kill) for s in range(q)]

def conflicting(tab,MP,keep,kill,colors):
    g=[]
    for c in range(colors):
        if (c,keep) not in tab or (c,kill) not in tab:continue
        a,l=tab[c,keep];b,r=tab[c,kill]
        if (a[0],MP[a[1]],a[2]) != (b[0],MP[b[1]],b[2]):
            g.append((tuple(l),tuple(r)))
    return g

def placements(conf):
    # Covers both ends (the whole support) of at least one key of every conflict.
    if not conf:return [(0,0)]
    starts=sorted({l for row in conf for l,r in row})
    out=[]
    for l in starts:
        hi=0
        for x in conf:
            can=[r for a,r in x if a>=l]
            if not can:break
            hi=max(hi,min(can))
        else:out.append((l,hi))
    return sorted(out,key=lambda lr:(lr[1]-lr[0],lr[0],lr[1]))

def state_path(w,MP,l,r,limit):
    Q=max(MP)+1
    assert 0<=l<=r<=len(w)
    assert w and all(w[t][3]==w[t+1][1] for t in range(len(w)-1))
    rem={}
    for t,(c,q,a,s,d) in enumerate(w):
        if l<=t<r:continue
        u=(c,MP[q]);v=(a,MP[s],d)
        if rem.setdefault(u,v)!=v:return 'outside',None,0
    a0=MP[w[l][1]] if l<len(w) else MP[w[-1][3]]
    b0=MP[w[r][1]] if r<len(w) else MP[w[-1][3]]
    lo=r-l
    # Backward feasibility with only the frozen outside table; constraints
    # from later in-window assignments are a subset of this relaxation.
    viable=[0]*(lo+1)
    viable[lo]=1<<b0
    for k in range(lo-1,-1,-1):
        c,q,a,s,d=w[l+k]
        f=0
        for j in range(Q):
            z=rem.get((c,j))
            if z is None:
                if viable[k+1]:f|=1<<j
            elif z[0]==a and z[2]==d and (viable[k+1]>>z[1])&1:
                f|=1<<j
        viable[k]=f
    if not (viable[0]>>a0)&1:return 'relaxed-impossible',None,0
    const=[0]*Q
    const[a0]=1;const[b0]=1
    for (c,s),(a,t,d) in rem.items():const[s]+=1;const[t]+=1
    add={};no=set();nodes=0;have_limit=False
    def visit(k,q):
        nonlocal nodes,have_limit
        if nodes>=limit:have_limit=True;return None
        nodes+=1
        if k==lo:return [q] if q==b0 else None
        c,old,a,s,d=w[l+k]
        key=(c,q)
        z=rem.get(key,add.get(key))
        if z is not None:
            x,t,y=z
            if x!=a or y!=d or not(viable[k+1]>>t&1):return None
            f=visit(k+1,t)
            return [q]+f if f is not None else None
        mark=(k,q,tuple(sorted(add.items())))
        if mark in no:return None
        # State labels never used outside or earlier in the new window are
        # exchangeable. At most one unused name is needed for a new bind.
        opts=[t for t in range(Q) if bool(viable[k+1]>>t&1)]
        opts.sort(key=lambda t:(t!=MP[s],t!=q,const[t]==0,t))
        fresh=False
        for t in opts:
            if const[t]==0 and t!=q:
                if fresh:continue
                fresh=True
            add[key]=(a,t,d);const[t]+=1;const[q]+=1
            v=visit(k+1,t)
            const[t]-=1;const[q]-=1;del add[key]
            if v is not None:return [q]+v
            if have_limit:return None
        no.add(mark)
        return None
    ans=visit(0,a0)
    if ans is None:return ('cap' if have_limit else 'impossible'),None,nodes
    R=rem.copy()
    for k in range(lo):
        c,q,a,s,d=w[l+k]
        assert R.setdefault((c,ans[k]),(a,ans[k+1],d))==(a,ans[k+1],d)
    return 'success',(ans,R),nodes

def from_trace(trace):
    return [(c,q,a,s,d) for v,r,c,q,a,s,d in trace]

def do_case(case,prog,limit=25_000,window_max=32):
    trace=run(case,prog)
    w=from_trace(trace)
    obs=observed(w)
    C,Q,init,R=prog
    data=[]
    for i in range(Q):
        for j in range(i+1,Q):
            MP=project(Q,i,j)
            conflict=conflicting(obs,MP,i,j,C)
            cand=placements(conflict)
            data.append((cand[0][1]-cand[0][0],i,j,cand,len(conflict)))
    assert len(data)==Q*(Q-1)//2
    counts=collections.Counter()
    hits=[]
    nodes=0
    for d,i,j,cand,nc in sorted(data):
        if d>window_max:break
        MP=project(Q,i,j)
        sub=[]
        # An alternate minimal left endpoint and a bounded symmetric expansion
        # test whether the shortest exterior-compatible window is too tight.
        for l,r in cand[:2]:
            if r-l<=window_max and (l,r) not in sub:sub.append((l,r))
        l,r=cand[0]
        center=((max(0,l-4),min(len(w),r+4)))
        if center[1]-center[0]<=window_max and center not in sub:sub.append(center)
        for l,r in sub:
            state,got,nn=state_path(w,MP,l,r,limit)
            counts[state]+=1;nodes+=nn
            if got:
                ans,R2=got
                prog2=(C,Q-1,init,R2)
                x=run(case,prog2)
                orig=[(a,b,c,d,e) for a,b,c,s,d,z,e in trace]
                new=[(a,b,c,d,e) for a,b,c,s,d,z,e in x]
                assert new==orig
                assert x[l][3]==MP[trace[l][3]] if l<len(x) else True
                if r<len(x):assert x[r][3]==MP[trace[r][3]]
                labels=[z[3] for z in x]+[x[-1][5]]
                ref=[MP[z[3]] for z in trace]+[MP[trace[-1][5]]]
                assert labels[:l+1]==ref[:l+1] and labels[r:]==ref[r:]
                hits.append(dict(pair=[i,j],window=[l,r],rules=len(R2),ans=ans))
                break
    return dict(C=C,Q=Q,steps=len(w),pairs=len(data),min_window=min(d for d,*_ in data),
      pair_windows={z:sum(d<=z for d,*_ in data) for z in [8,16,32,64,128,256]},
      tested=dict(counts),hits=hits,nodes=nodes)

def brute(w,MP,l,r):
    table={}
    for t,(c,q,a,s,d) in enumerate(w):
        if not (l<=t<r):
            if table.setdefault((c,MP[q]),(a,MP[s],d))!=(a,MP[s],d):
                return False
    start=MP[w[l][1]] if l<len(w) else MP[w[-1][3]]
    end=MP[w[r][1]] if r<len(w) else MP[w[-1][3]]
    for a in itertools.product(range(max(MP)+1),repeat=max(0,r-l-1)):
        P=(start,*a,end)
        copy=table.copy()
        for k,(color,q,paint,s,move) in enumerate(w[l:r]):
            v=(paint,P[k+1],move)
            if copy.setdefault((color,P[k]),v)!=v:break
        else:
            return True
    return False

def units():
    rng=random.Random(5605536)
    span_ct=0
    solve_ct=0
    old_key_split=0
    success=0
    example=None
    for _ in range(500):
        T=rng.randrange(3,20)
        raw=[tuple(sorted(rng.sample(range(T+1),2))) for k in range(rng.randrange(2,12))]
        conf=list(zip(raw[::2],raw[1::2]))
        u=min(r-l for l,r in placements(conf))
        v=min(r-l for l in range(T+1) for r in range(l,T+1)
              if all(any(l<=x and y<=r for x,y in z) for z in conf))
        assert u==v;span_ct+=1
    for k in range(750):
        C=rng.randrange(2,4);Q=rng.randrange(3,5)
        D=[[(rng.randrange(C),rng.randrange(Q),rng.randrange(4)) for q in range(Q)] for c in range(C)]
        w=[];q=0
        M=rng.randrange(6,15)
        for t in range(M):
            c=rng.randrange(C);a,s,d=D[c][q]
            w.append((c,q,a,s,d));q=s
        if len(set(x[1] for x in w))!=Q:continue
        tab=observed(w)
        for i,j in itertools.combinations(range(Q),2):
            MP=project(Q,i,j)
            for l,r in placements(conflicting(tab,MP,i,j,C))[:2]:
                if r-l>7:continue
                res,x,nn=state_path(w,MP,l,r,200_000)
                assert res!='cap'
                target=brute(w,MP,l,r)
                assert (res=='success')==target,(w,MP,l,r,res)
                solve_ct+=1
                if res!='success':continue
                success+=1
                ans,_=x
                labels=[MP[z[1]] for z in w]+[MP[w[-1][3]]]
                labels[l:r+1]=ans
                q={}
                for t,(c,s,*_) in enumerate(w):
                    q.setdefault((c,s),set()).add(labels[t])
                if any(len(v)>1 for v in q.values()):
                    old_key_split+=1
                    if example is None:
                        example=dict(C=C,Q=Q,trace=w,merge=[i,j],window=[l,r],states=labels)
    assert old_key_split>0
    return dict(span_tests=span_ct,solver_tests=solve_ct,successes=success,old_key_split=old_key_split,example=example)

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('datasets',type=Path)
    p.add_argument('--window',type=int,default=32)
    opt=p.parse_args()
    print(json.dumps(dict(synthetic=units()),separators=(',',':')),flush=True)
    for f in sorted((opt.datasets/'corridor/in').glob('*.txt')):
        case=read_case(f)
        prog=parse_output((opt.datasets/'corridor-fixed'/f'{f.stem}.base.out').read_text(),case[0])
        print(json.dumps(dict(case=f.stem,**do_case(case,prog,window_max=opt.window)),separators=(',',':')),flush=True)
if __name__=='__main__':main()
