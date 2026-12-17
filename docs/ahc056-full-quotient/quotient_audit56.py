#!/usr/bin/env python3
"""Fixed AHC056 two-sorted functional quotient; never edit any existing rule."""
import argparse,collections,itertools,json,random
from pathlib import Path
from tile_trace56 import parse_output,read_case,run

def labels(p):
    q={}
    return tuple(q.setdefault(x,len(q)) for x in p)

def rvalid(part,R):
    c,s=part
    z={}
    for a,b,x,y,d in R:
        k=(c[a],s[b])
        rhs=(c[x],s[y],d)
        if z.setdefault(k,rhs)!=rhs:return False
    return True

def close(part,R,seeds):
    c=list(part[0]);s=list(part[1])
    def root(a,i):
        while a[i]!=i:
            a[i]=a[a[i]];i=a[i]
        return i
    def merge(a,i,j):
        i,j=root(a,i),root(a,j)
        if i==j:return False
        if i>j:i,j=j,i
        a[j]=i
        return True
    for axis,i,j in seeds: merge(s if axis else c,i,j)
    while True:
        z={};ch=0
        col=[root(c,i) for i in range(len(c))]
        sta=[root(s,i) for i in range(len(s))]
        for a,b,x,y,d in R:
            k=(col[a],sta[b])
            if k not in z:
                z[k]=(x,y,d)
                continue
            X,Y,D=z[k]
            if D!=d:return None
            ch += merge(c,x,X)
            ch += merge(s,y,Y)
        if not ch:return tuple(col),tuple(sta)

def pairs(n,m):
    return [(axis,i,j) for axis,k in enumerate((n,m)) for i in range(k) for j in range(i)]

def objective(part):return sum(len(set(a)) for a in part)

def brute_partitions(n):
    def rec(v):
        if len(v)==n:
            yield tuple(v)
        else:
            for i in range(max(v)+2):yield from rec(v+[i])
    return list(rec([0]))

def exhaustive(n,m,R):
    B=brute_partitions
    return {(p,q) for p in B(n) for q in B(m) if rvalid((p,q),R)}

def normal(p):return tuple(labels(x) for x in p)

def reachable(n,m,R):
    base=tuple(range(n)),tuple(range(m))
    todo=[base]; known={normal(base)}
    for u in todo:
        for axis,i,j in pairs(n,m):
            if u[axis][i]==u[axis][j]:continue
            v=close(u,R,[(axis,i,j)])
            if v is not None and normal(v) not in known:
                known.add(normal(v));todo.append(v)
    return known

def greed(n,m,R,order):
    p=tuple(range(n)),tuple(range(m))
    for a,i,j in order:
        if p[a][i]!=p[a][j]:
            q=close(p,R,[(a,i,j)])
            if q is not None:p=q
    return p

def units():
    rng=random.Random(5603291)
    global_count=0;has_choice=0;greedy_lost=0;even4_lost=0;trials=800
    best_example=None
    for k in range(trials):
        n=k%3+2;m=k//3%3+2
        # Partial deterministic table; 'unused labels' are deliberately permitted
        # here but reported separately on real fixed outputs.
        f=rng.uniform(.40,.95)
        R=[(i,j,rng.randrange(n),rng.randrange(m),rng.randrange(4))
                       for i in range(n) for j in range(m) if rng.random()<f]
        target=exhaustive(n,m,R)
        got=reachable(n,m,R)
        assert got==target,(k,n,m,R)
        good=min(map(objective,target))
        A=pairs(n,m)
        out=objective(greed(n,m,R,A))
        global_count+=len(target)
        has_choice+=good<n+m
        if out>good:
            greedy_lost+=1
            if best_example is None or out-good>best_example['gap']:
                best_example=dict(C=n,Q=m,R=R,greedy=out,optimum=good,gap=out-good)
        v=out
        for _ in range(3):
            rng.shuffle(A);v=min(v,objective(greed(n,m,R,A)))
        even4_lost+=v>good
    return dict(trials=trials,solutions=global_count,improvable=has_choice,
                single_greedy_misses=greedy_lost,four_greedy_misses=even4_lost,
                strong_example=best_example)

def audit_case(N,M,init,Rin):
    R=[(c,q,a,s,d) for (c,q),(a,s,d) in Rin.items()]
    # First-pass different-direction collision is necessary and immediately exact.
    cd=[[0]*5 for _ in range(N)]
    sd=[[0]*5 for _ in range(M)]
    use_c=set(init);use_q={0}
    for c,q,a,s,d in R:
        cd[c][d]|=1<<q;sd[q][d]|=1<<c
        use_c|={c,a};use_q|={q,s}
    def conflict(a,b):
        x,y,s=0,0,0
        for u,v in zip(a,b):x|=u;y|=v;s|=(u&v)
        return bool((x&y)&~s)
    initial=tuple(range(N)),tuple(range(M))
    first=[0,0];later=[0,0];ok=[0,0];bad_examples=[];viable=[]
    for k,i,j in pairs(N,M):
        dim=sd if k else cd
        if conflict(dim[i],dim[j]):
            first[k]+=1;continue
        sat=close(initial,R,[(k,i,j)])
        if sat is None:
            later[k]+=1
            if len(bad_examples)<4:bad_examples.append((k,i,j))
        else:
            ok[k]+=1;assert rvalid(sat,R)
            viable.append((k,i,j,objective(sat)))
    origins=pairs(N,M)
    sumq=[objective(greed(N,M,R,A)) for A in (origins,origins[::-1])] if viable else [N+M,N+M]
    return dict(C=N,Q=M,rules=len(R),unused_colors=N-len(use_c),unused_states=M-len(use_q),
      direct=first,late=later,possible=ok,feasible_examples=viable[:12],example_forced_bad=bad_examples,
      best_one=min((z[-1] for z in viable),default=N+M),two_greedy=sumq,
      global_certificate=not viable)

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('datasets',type=Path)
    a=p.parse_args()
    print(json.dumps({'synthetic':units()},separators=(',',':')))
    for f in sorted((a.datasets/'corridor/in').glob('*.txt')):
        case=read_case(f)
        t=parse_output((a.datasets/'corridor-fixed'/f'{f.stem}.base.out').read_text(),case[0])
        trace=run(case,t)
        print(json.dumps(dict(case=f.stem,steps=len(trace),**audit_case(*t)),separators=(',',':')))
if __name__=='__main__':main()
