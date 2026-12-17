from tile_trace56 import parse_output,read_case,run
from quotient_audit56 import pairs
import argparse,collections,json
from pathlib import Path

def trace_close(N,M,R,seed):
    c=list(range(N));s=list(range(M))
    def root(a,i):
        while a[i]!=i:i=a[i]
        return i
    def merge(a,x,y):
        x,y=root(a,x),root(a,y)
        if x==y:return False
        a[max(x,y)]=min(x,y)
        return True
    k,a,b=seed
    assert merge(s if k else c,a,b)
    proof=[]
    while True:
        seen={};more=False
        for i,(x,q,z,r,d) in enumerate(R):
            key=(root(c,x),root(s,q))
            if key not in seen:seen[key]=i;continue
            j=seen[key]
            X,Q,Z,S,D=R[j]
            assert root(c,x)==root(c,X) and root(s,q)==root(s,Q)
            if d!=D:
                proof.append(("conflict",i,j))
                return proof
            if merge(c,z,Z):
                proof.append(("color",i,j));more=True
            if merge(s,r,S):
                proof.append(("state",i,j));more=True
        if not more:return None

def replay(N,M,R,seed,proof):
    c=list(range(N));s=list(range(M))
    def root(a,i):
        while a[i]!=i:i=a[i]
        return i
    def union(a,i,j):
        i,j=root(a,i),root(a,j)
        assert i!=j
        a[i]=j
    k,x,y=seed
    union(s if k else c,x,y)
    seen=False
    for h,i,j in proof:
        assert not seen
        a,b,x,y,d=R[i];A,B,X,Y,D=R[j]
        assert root(c,a)==root(c,A) and root(s,b)==root(s,B)
        if h=="conflict":
            assert d!=D;seen=True
        elif h=="color":
            assert d==D;union(c,x,X)
        elif h=="state":
            assert d==D;union(s,y,Y)
        else:raise AssertionError(h)
    assert seen

def by_frame(case,prog):
    C,Q,init,Rin=prog
    R=[(c,q,a,s,d) for (c,q),(a,s,d) in Rin.items()]
    ordc=[collections.defaultdict(set) for _ in range(C)]
    ordq=[collections.defaultdict(set) for _ in range(Q)]
    for i,(c,q,a,s,d) in enumerate(R):
        ordc[c][q].add(i);ordq[q][c].add(i)
    direct=0
    interesting=[]
    for ax,x,y in pairs(C,Q):
        A=ordq if ax else ordc
        witness=None
        for k in sorted(A[x].keys() & A[y].keys()):
            i=next(iter(A[x][k]));j=next(iter(A[y][k]))
            if R[i][-1]!=R[j][-1]:
                witness=[("conflict",i,j)]
                break
        if witness is None:
            witness=trace_close(C,Q,R,(ax,x,y))
            assert witness is not None
            interesting.append(dict(seed=(ax,x,y),reasons=witness))
        else:
            direct+=1
        replay(C,Q,R,(ax,x,y),witness)
    return dict(direct=direct,propagated=len(interesting),witness=interesting)

def check_all():
    p=argparse.ArgumentParser();p.add_argument('datasets',type=Path)
    a=p.parse_args()
    for f in sorted((a.datasets/'corridor/in').glob('*.txt')):
        case=read_case(f)
        pr=parse_output((a.datasets/'corridor-fixed'/f'{f.stem}.base.out').read_text(),case[0])
        run(case,pr)
        print(json.dumps(dict(case=f.stem,**by_frame(case,pr)),separators=(',',':')))
if __name__=="__main__":check_all()
