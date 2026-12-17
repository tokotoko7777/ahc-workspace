#!/usr/bin/env python3
"""Analytic cycle-risk bounds in an independent, public synthetic model."""
import itertools
import json
import math
import numpy as np

def exact(W):
    n=len(W)
    p=np.array(W)+np.eye(n)
    mass1=loss=0.
    by=np.zeros(n)
    for o in itertools.permutations(range(n)):
        ids=[i for i in range(n) if i!=o[i]]
        k=len(ids)
        if not k:continue
        v=math.prod(p[i,o[i]] for i in ids)
        mass1+=v
        loss+=v*(1.-.8**k)
        for i in ids:by[i]+=v
    return (mass1/(1.+mass1),loss/(1.+mass1),by/(1.+mass1))

def old(W):
    D=-np.log(np.maximum(W,math.exp(-28.)))
    np.fill_diagonal(D,0.)
    S=D.copy()
    for i in range(len(W)):S=np.minimum(S,S[:,i,None]+S[None,i,:])
    g=D+S.T
    e=np.exp(-g)
    e[g>=28.]=0.
    np.fill_diagonal(e,0.)
    return e.sum(1)

def bound(W):
    n=len(W)
    two=float(np.einsum("ij,ji->",W,W))
    three=float(np.trace(W@W@W))
    d=two/2+three/3
    low=d/(1.+d)
    no_scale=float(W.sum(1).max())
    x=np.ones(n)
    for _ in range(16):x=1.+W@x
    A=W*x[None,:]/x[:,None]
    r=float(A.sum(1).max())
    result=dict(lower=low,raw_r=no_scale,r=r)
    if r>=1-1e-10:return result
    a2=A@A
    a3=a2@A
    # A is an exact positive diagonal similarity in the mathematical model.
    # For each k>=K+1, tr(A^k) <= r^(k-1) sum_i max_j A[j,i].
    column_max=float(A.max(0).sum())
    tail=column_max*r**3/(4*(1-r))
    # This is never worse than the coarser n*r**4/(4*(1-r)).
    assert tail<=n*r**4/(4*(1-r))+1e-14
    c2,c3=float(a2.trace()/2),float(a3.trace()/3)
    row_hi=np.diag(a2)+np.diag(a3)+A.max(0)*r**3/(1.-r)
    p_hi=-math.expm1(-(c2+c3+tail))
    loss_hi=-math.expm1(-((1-.8**2)*c2+(1-.8**3)*c3+tail))
    sg,ld=np.linalg.slogdet(np.eye(n)-A)
    st,lt=np.linalg.slogdet(np.eye(n)-.8*A)
    assert sg==st==1
    det_hi=-math.expm1(ld)
    det_loss_hi=-math.expm1(ld-lt)
    assert p_hi+1e-12>=det_hi and loss_hi+1e-12>=det_loss_hi
    return dict(**result,p_hi=p_hi,loss_hi=loss_hi,det_hi=det_hi,det_loss_hi=det_loss_hi,row_hi=row_hi)

def run():
    rng=np.random.default_rng(220601734)
    families=['diffuse','one-way','cycle','ambiguous']
    summary={}
    used=0
    for f in families:
        rows=0; cases=0; cert=0; improved=0; old_under=0; tighter=[]; loose=[]
        for rep in range(48):
            n=3+(rep%6)
            if f=='diffuse':
                W=np.exp(-rng.uniform(6,18,(n,n)))
            elif f=='one-way':
                W=np.triu(rng.uniform(.10,.88,(n,n)),1)+np.tril(np.exp(-rng.uniform(8,18,(n,n))),-1)
            elif f=='cycle':
                W=np.exp(-rng.uniform(11,21,(n,n)))
                for idx in range(n):
                    W[idx,(idx+1)%n]=math.exp(-rng.uniform(1.,3.))
                    if idx%2==0:W[(idx+1)%n,idx]=math.exp(-rng.uniform(1.,4.))
            else:
                W=np.exp(-rng.uniform(.05,2.5,(n,n)))
            np.fill_diagonal(W,0.)
            pa,loss,exrows=exact(W)
            b=bound(W)
            g=old(W)
            cases+=1; rows+=n; used+=math.factorial(n)
            old_under+=int(np.sum(g+1e-12<exrows))
            assert b['lower']<=pa+1e-12,(f,rep,b,pa)
            if 'p_hi' in b:
                cert+=1
                improved+=int(b['raw_r']>=1)
                assert pa<=b['det_hi']+1e-12<=b['p_hi']+2e-12,(f,rep,b,pa)
                assert loss<=b['det_loss_hi']+1e-12<=b['loss_hi']+2e-12,(f,rep,b,loss)
                assert np.all(exrows<=b['row_hi']+1e-12),(f,rep,b,exrows)
                tighter.append(b['det_loss_hi']/loss)
                loose.append(b['loss_hi']/loss)
        summary[f]=dict(cases=cases,rows=rows,cert=cert,scaling_rescued=improved,old_under_rows=old_under,
                       median_det_loss_ratio=(float(np.median(tighter)) if tighter else None),
                       median_trunc_loss_ratio=(float(np.median(loose)) if loose else None))
    # Same old confident rows, but family-wide aggregate matters.
    n=100
    W=np.zeros((n,n))
    eps=math.exp(-8.55)
    for i in range(0,n,2):W[i,i+1]=W[i+1,i]=math.sqrt(eps)
    exact_p=-math.expm1(-50*math.log1p(eps))
    exact_loss=-math.expm1(50*(math.log1p(.8**2*eps)-math.log1p(eps)))
    b=bound(W)
    assert exact_p<=b['det_hi']+1e-12 and exact_loss<=b['det_loss_hi']+1e-12
    assert max(old(W))<math.exp(-8.5)
    summary['disjoint100']=dict(old_max_row_risk=float(max(old(W))),exact_any_error=exact_p,
        exact_score_factor_loss=exact_loss,trace_loss_bound=b['loss_hi'],det_loss_bound=b['det_loss_hi'])
    W=np.zeros((8,8))
    W[0,1]=.6
    for i in range(2,8):W[1,i]=.01;W[i,0]=.025
    pa,loss,by=exact(W)
    b=bound(W)
    summary['shared_first_edge']=dict(old_source=float(old(W)[0]),actual_source=float(by[0]),
        old_rows=float(max(old(W))),actual_any=pa,exact_loss=loss,det_loss_bound=b['det_loss_hi'])
    print(json.dumps(dict(enumerated_permutations=used,summary=summary),indent=2))
if __name__=='__main__':run()


def positive_det(W,t):
    A=np.array(t*W,dtype=np.longdouble)
    logdet=np.longdouble(0)
    for k in range(len(A)):
        z=A[k,k]
        p=1-z
        if not p>1e-9:
            return None
        logdet+=np.log1p(-z)
        A[k+1:,k+1:]+=(A[k+1:,k,None]/p)*A[None,k,k+1:]
    return logdet

def directed_det(W,t,high_w):
    # Exact supplied inputs and positive arithmetic; use IEEE one-step bounds.
    inf=np.longdouble(np.inf); zero=np.longdouble(0); one=np.longdouble(1)
    direction=inf if high_w else -inf
    def move(x,d):return np.nextafter(x,d)
    A=np.maximum(zero,move(np.array(t*W,dtype=np.longdouble),direction))
    # A finite t<1 preserves zero edges. Upward widening need not inject subnormals
    # in locations known exactly zero.
    A[W==0]=0
    piv_prod=one
    for k in range(len(A)):
        z=A[k,k]
        p=move(one-z,-direction)
        if not p>1e-9:return None
        piv_prod=move(piv_prod*p,-direction)
        if k+1==len(A):continue
        numerator=np.maximum(zero,move(A[k+1:,k,None]*A[None,k,k+1:],direction))
        pass_v=np.maximum(zero,move(numerator/p,direction))
        A[k+1:,k+1:]=np.maximum(zero,move(A[k+1:,k+1:]+pass_v,direction))
    return piv_prod

def shadow_run():
    r=np.random.default_rng(22062062)
    rows=[]
    for j in range(480):
        n=3+j%6
        density=j//120
        if density==0:
            W=np.exp(-r.uniform(7,20,(n,n)))
        elif density==1:
            W=np.triu(r.uniform(.05,.9,(n,n)),1)+np.tril(np.exp(-r.uniform(8,25,(n,n))),-1)
        elif density==2:
            W=np.exp(-r.uniform(.08,3.8,(n,n)))
        else:
            W=np.exp(-r.uniform(1.0,4.6,(n,n)))
        np.fill_diagonal(W,0.)
        rho=float(np.max(abs(np.linalg.eigvals(W))))
        a=positive_det(W,1.)
        assert (a is not None)==(rho<1.),(rho,a)
        if a is None:
            rows.append((False,density))
            continue
        b=positive_det(W,.8)
        logf=np.linalg.slogdet(np.eye(n)-W)[1]
        logt=np.linalg.slogdet(np.eye(n)-.8*W)[1]
        assert abs(a-logf)<1e-11 and abs(b-logt)<1e-11
        l=directed_det(W,np.longdouble(1),True)
        t=np.nextafter(np.longdouble(4)/np.longdouble(5),np.longdouble(-np.inf))
        u=directed_det(W,t,False)
        upper=float(np.nextafter(1-np.nextafter(l/u,np.longdouble(-np.inf)),np.longdouble(np.inf)))
        ref=-np.expm1(a-b)
        # Direct double comparison with tolerance because independent exp/log
        # and rounded Taylor .8 use distinct final representations.
        assert upper+2e-15>=ref>=0. and upper-ref<2e-13
        if j%8==0:
            pa,L,_=exact(W)
            assert upper+1e-12>=L
        rows.append((True,density,float(abs(a-logf)),float(abs(b-logt)),float(upper-ref)))
    good=[x for x in rows if x[0]]
    print(json.dumps(dict(rows=len(rows),positive=len(good),fail=len(rows)-len(good),
        positive_by=[sum(x[1]==i for x in good) for i in range(4)],
        log_max1=max(x[2] for x in good),log_max08=max(x[3] for x in good),
        bound_max_slack=max(x[4] for x in good))))
if __name__=='__main__':shadow_run()
