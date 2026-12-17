#!/usr/bin/env python3
import itertools,math
from collections import Counter
import numpy as np
from scipy.integrate import quad
from phase import Counts,Public,channel,gauss,info,likelihood,mask_sigs,mu,stripe_candidate

def make(n,shapes):
    text=f'{n} {len(shapes)} 0.10\n'
    for p in shapes:text+=str(len(p))+' '+' '.join(f'{i} {j}' for i,j in p)+'\n'
    return Public(text.encode())

def brute(sigs,ks,e,reply):
    shape=[len(z) for z in sigs];weight=1/math.prod(shape)
    T=Counter();M=[np.zeros(i) for i in shape]
    for ind in itertools.product(*map(range,shape)):
        tot=tuple(sum(a) for a in zip(*(x[i] for x,i in zip(sigs,ind,strict=True)),strict=True))
        T[tot]+=weight
        p=weight
        for k,t,r in zip(ks,tot,reply,strict=True):
            if k==1:f=float(t==r)
            else:
                m=mu(k,e,t);s=math.sqrt(k*e*(1-e))
                if r==0:f=.5*math.erfc((m-.5)/(math.sqrt(2.)*s))
                elif r-.5>=m:
                    f=.5*(math.erfc((r-.5-m)/(math.sqrt(2.)*s))-math.erfc((r+.5-m)/(math.sqrt(2.)*s)))
                else:
                    f=.5*(math.erfc((m-r-.5)/(math.sqrt(2.)*s))-math.erfc((m-r+.5)/(math.sqrt(2.)*s)))
            p*=f
        for a,i in zip(M,ind,strict=True):a[i]+=p
    dg=sum(M[0])
    return T,M,dg

def main():
    L=[(0,0),(1,0),(2,0),(2,1)]
    square=[(0,0),(0,1),(1,0),(1,1)]
    known=make(6,[L])
    stripe=[stripe_candidate(known,1,0,4,1,0),stripe_candidate(known,0,1,5,2,2)]
    s=mask_sigs(known,[q.f for q in stripe])[0]
    i={tuple(c):i for i,c in enumerate(known.shift[0])}
    assert tuple(s[i[0,0]])!=tuple(s[i[1,0]]) and tuple(s[i[0,0]])!=tuple(s[i[0,2]])
    assert len(np.unique(s,axis=0))==12
    fixed=make(6,[square])
    phase2=[stripe_candidate(fixed,a,b,2,1,0) for a,b in [(1,0),(0,1),(1,1)]]
    zz=mask_sigs(fixed,[q.f for q in phase2]);assert len(np.unique(zz[0],axis=0))==1
    a=Counts(zz);assert info(a,[q.k for q in phase2],.1)<1e-13
    back,p=a.posterior(likelihood(a,[q.k for q in phase2],.1,[0,3,5]))
    assert np.allclose(back[0],1/25,rtol=0,atol=1e-15)
    boundary=make(5,[[ (0,0),(0,1),(0,2),(0,3),(0,4) ],square])
    q=stripe_candidate(boundary,0,1,5,1,1)
    assert np.all(q.f[0]==1) and np.any(q.f[1]==0)
    assert np.array_equal(q.f[0],boundary.count(q.mask)[0])
    rng=np.random.default_rng(0xf017a414)
    checked=0;checked_z=0;pmfcheck=0;synth_n=0
    for j in range(101):
        n=int(rng.integers(4,12));case=make(n,[L,square])
        for _ in range(12):
            a,b=((1,0),(0,1),(1,-2),(2,1),(1,1))[int(rng.integers(5))]
            p=int(rng.integers(2,13));w=int(rng.integers(1,p));phi=int(rng.integers(p))
            c=stripe_candidate(case,a,b,p,w,phi)
            for x,y in zip(c.f,case.count(c.mask),strict=True):
                assert np.array_equal(x,y);synth_n+=len(x)
            checked+=1
    for j in range(192):
        d=1+j%3;mode=j%8
        ks=[1 if mode in (1,5) and i==0 else int(rng.integers(2,37)) for i in range(d)]
        e=int(rng.integers(1,21))*.01
        x=[]
        for _ in range(int(rng.integers(1,5))):
            x.append(np.vstack([rng.integers(0,2 if k==1 else 9,size=3) for k in ks]).T)
        truth=[int(rng.integers(3)) for a in x]
        y=[]
        for i,k in enumerate(ks):
            t=int(sum(a[r,i] for a,r in zip(x,truth,strict=True)))
            if k==1:y.append(t)
            else:y.append(max(0,math.floor(mu(k,e,t)+math.sqrt(k*e*(1.-e))*rng.normal()+.5)))
        step=Counts(x);signal=likelihood(step,ks,e,y)
        rel,den=step.posterior(signal)
        ref,mar,match=brute(x,ks,e,y)
        ex=np.zeros(step.mass.shape)
        for z,p in ref.items():ex[tuple(z-step.low)]=p
        assert np.max(np.abs(step.mass-ex))<1e-14,(j,step.mass.max(),ex.max())
        assert abs(den-match)<=3e-13*max(den,match)
        assert all(np.max(np.abs(a-b/match))<7e-13 for a,b in zip(rel,mar,strict=True))
        checked_z+=len(ref);pmfcheck+=sum(map(len,x))
    quadratures=0
    for k,e,t in [(2,.01,0),(10,.12,18),(400,.20,0),(37,.20,76),(160,.03,53),(3,.12,31)]:
        z=mu(k,e,t);sd=math.sqrt(k*e*(1-e))
        for r in [0,1,2,int(z),int(z)+1,int(z)+8]:
            if r<0:continue
            low=-np.inf if r==0 else (r-.5-z)/sd
            top=(r+.5-z)/sd
            v=quad(lambda x:math.exp(-x*x/2)/math.sqrt(2*math.pi),low,top,epsabs=1e-13)[0]
            assert abs(v-gauss(r,z,sd))<7e-13,(k,e,t,r,v,gauss(r,z,sd))
            quadratures+=1
        a,_=channel(np.arange(2*t+3),k,e)
        assert np.allclose(a.sum(1),1.,rtol=0.,atol=5e-15)
    # No conditional covariance by shared query cells; between mutually
    # exclusive count vectors, independent noise does not remove unconditional coupling.
    x=[np.array([[0,0],[2,2],[4,4]])]
    c=Counts(x);y=likelihood(c,[5,5],.1,[2,3])
    for v in (0,2,4):
        p=gauss(2,mu(5,.1,v),math.sqrt(.45))*gauss(3,mu(5,.1,v),math.sqrt(.45))
        assert abs(y[v,v]-p)<1e-15
    v=info(c,[5,5],.10)
    one=info(Counts([x[0][:,:1]]),[5],.10)
    assert one<v<2*one
    print(f'phase count direct={checked} masks/{synth_n} field-shift counts; brute convolution/reverse=192 laws/{checked_z} joint atoms/{pmfcheck} positions; independent integral={quadratures}; single-L unique=12; symmetric 2x2 info=0; shared-count MI single={one:.9f}, joint={v:.9f}')
if __name__=='__main__':main()
