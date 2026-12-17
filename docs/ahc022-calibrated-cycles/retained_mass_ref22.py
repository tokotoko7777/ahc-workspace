from posterior_surrogates22 import permutations,murty,synthetic_cases
import math,json
import numpy as np

def down(x):return np.maximum(np.longdouble(0),np.nextafter(x,np.longdouble(-np.inf)))
def up(x):return np.nextafter(x,np.longdouble(np.inf))

def detlo(W):
    A=np.array(W,dtype=np.longdouble)
    n=len(A)
    det=np.longdouble(1)
    for k in range(n):
        p=down(np.longdouble(1)-A[k,k])
        if not p>1e-9:return None
        det=down(det*p)
        if k+1<n:
            num=A[k+1:,k,None]*A[None,k,k+1:]
            term=up(up(num)/p)
            exact_zero=(A[k+1:,k,None]==0)|(A[None,k,k+1:]==0)
            term=np.where(exact_zero,0,term)
            A[k+1:,k+1:]=up(A[k+1:,k+1:]+term)
    return det

def retained(W, K):
    # Input W consists of represented nonnegative weights, diag zero.
    # K contains distinct already enumerated permutations in the common MAP column order.
    W=np.array(W,dtype=np.longdouble)
    n=len(W)
    assert np.all(np.diag(W)==0) and np.all(W>=0)
    assert len(K)==len({tuple(r) for r in K})
    L=detlo(W)
    s=np.longdouble(0)
    for q in K:
        a=np.longdouble(1)
        assert sorted(q)==list(range(n))
        for i,j in enumerate(q):
            if i!=j:a=down(a*W[i,j])
        s=down(s+a)
    return (None if L is None else min(1,down(s*L))),s,L


def known_cycles(K):
    known=set()
    for p in K:
        vis=set()
        for i in range(len(p)):
            if i in vis:continue
            k=i; ring=[]
            while k not in vis:
                vis.add(k);ring.append(k)
                k=p[k]
            if len(ring)>1:
                r=ring.index(min(ring)); known.add(tuple(ring[r:]+ring[:r]))
    return sorted(known)

def improve_retained(W, K, z, det):
    if det is None:return None,0
    cycles=known_cycles(K)
    ud=np.longdouble(1)
    for cyc in cycles:
        q=np.longdouble(1)
        for i,j in zip(cyc,cyc[1:]+cyc[:1]):
            q=down(q*W[i,j])
        fac=up(1-down(q*q))
        if not fac>0:return None,len(cycles)
        ud=up(ud*fac)
    return min(1,down(down(det/ud)*z)),len(cycles)

def upper_weight_model(C,pi):
    X=np.array(C,dtype=np.longdouble)
    A=X[:,pi]-np.diag(X[:,pi])[:,None]
    W=np.exp(-A)
    np.fill_diagonal(W,0)
    return W

def retention_check():
    groups={}
    for f,rep,n,S,C,T in synthetic_cases():
        q=groups.setdefault(f,[])
        vals,top=murty(C,64)
        pi=top[0]
        inv=np.empty(n,dtype=np.int16)
        inv[pi]=range(n)
        W=upper_weight_model(C,pi)
        relative=inv[top]
        p0=permutations(n)
        A=W+np.eye(n,dtype=np.longdouble)
        true=np.prod(A[np.arange(n),relative],axis=1).sum()/np.prod(A[np.arange(n),p0],axis=1).sum()
        L,z,d=retained(W,relative)
        assert L is None or L<=true+1e-15,(f,rep,L,true)
        better,k=improve_retained(W,relative,z,d)
        assert better is None or (better<=true+1e-15 and better+1e-15>=L),(f,rep,L,better,true)
        q.append((float(true),None if L is None else float(L),None if better is None else float(better),k))
    summary={}
    for f,tab in groups.items():
        a=[c for true,c,new,k in tab if c is not None]
        b=[new for true,c,new,k in tab if new is not None]
        summary[f]=dict(cases=len(tab),det_ok=len(a),
                        cert_80=sum(c>=.8 for c in a),cert_90=sum(c>=.9 for c in a),
                        cert_95=sum(c>=.95 for c in a),
                        min_cert=(min(a) if a else None),median_cert=(float(np.median(a)) if a else None),
                        median_true=float(np.median([x[0] for x in tab])),
                        improved_cert_90=sum(c>=.9 for c in b),improved_cert_95=sum(c>=.95 for c in b),
                        improved_cert_med=float(np.median(b)) if b else None,
                        max_known=max(x[3] for x in tab))
    W=np.ones((7,7),dtype=np.longdouble)-np.eye(7,dtype=np.longdouble)
    q=permutations(7)[:64]
    c,z,L=retained(W,q)
    assert c is None and abs(float(z)-64)<1e-14
    W=np.zeros((4,4),dtype=np.longdouble)
    for i in range(4): W[i,(i+1)%4]=.5
    q=np.array([[0,1,2,3],[1,2,3,0]])
    c,z,L=retained(W,q)
    assert abs(float(c)-255./256)<1e-13
    v,k=improve_retained(W,q,z,L)
    assert abs(float(v)-1)<1e-14 and k==1
    print(json.dumps(dict(summary=summary,uniform7=dict(top64=64/math.factorial(7),cert_available=False),
                          pure_cycle4=dict(top2=1.,lower=float(c),det_lower=float(L),with_known=float(v)))))
if __name__=='__main__':retention_check()
