from state_window56 import observed,project,placements,conflicting,state_path,brute
from quotient_audit56 import pairs,close
import random,itertools,json

def irreducible_witness():
    rng=random.Random(56042207)
    N,Q=3,3
    base=tuple(range(N)),tuple(range(Q))
    for k in range(100000):
        D=[[(rng.randrange(N),rng.randrange(Q),rng.randrange(4)) for q in range(Q)] for c in range(N)]
        seq=[];q=0
        M=rng.randrange(7,17)
        for t in range(M):
            c=rng.randrange(N);a,nxt,d=D[c][q]
            seq.append((c,q,a,nxt,d));q=nxt
        if len(set(x[1] for x in seq))<Q:continue
        R=list(dict.fromkeys(seq))
        if any(close(base,R,[p]) is not None for p in pairs(N,Q)):continue
        tab=observed(seq)
        for i,j in itertools.combinations(range(Q),2):
            MP=project(Q,i,j)
            for l,r in placements(conflicting(tab,MP,i,j,N))[:2]:
                if r-l>10:continue
                status,z,nodes=state_path(seq,MP,l,r,300_000)
                if z is None:continue
                ans,T=z
                assert brute(seq,MP,l,r)
                v=[MP[x[1]] for x in seq]+[MP[seq[-1][3]]]
                v[l:r+1]=ans
                m={}
                for t,(c,q,a,b,d) in enumerate(seq):m.setdefault((c,q),set()).add(v[t])
                spl=sorted(key for key,lst in m.items() if len(lst)>1)
                if not spl:continue
                print(json.dumps(dict(seed=56042207,iteration=k,C=N,Q=Q,traj=seq,
                     irreducible_rules=R,merge=[i,j],window=[l,r],states=v,splits=spl,nodes=nodes),
                     separators=(',',':')))
                return
    raise AssertionError('no irreducible witness')
if __name__=='__main__':irreducible_witness()
