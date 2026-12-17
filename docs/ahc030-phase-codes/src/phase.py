#!/usr/bin/env python3
"""Blind public prior planner and exact fixed-work posterior, not a submission."""
import argparse,csv,hashlib,itertools,json,math,time
from pathlib import Path
from dataclasses import dataclass
import numpy as np
from scipy.special import ndtr

class Public:
    def __init__(self,data):
        lines=data.splitlines()
        self.n,self.m,e=lines[0].split()
        self.n,self.m,self.e=int(self.n),int(self.m),float(e)
        assert len(lines)==self.m+1,'planner accepts only official public header'
        n=self.n
        self.yy,self.xx=np.divmod(np.arange(n*n,dtype=np.int16),n)
        self.shape=[];self.shift=[];self.pos=[]
        for line in lines[1:]:
            z=list(map(int,line.split()))
            assert len(z)==1+2*z[0]
            xy=np.array(z[1:],np.int16).reshape(-1,2)
            assert len(set(map(tuple,xy)))==len(xy)
            sh=np.array(list(itertools.product(range(n-max(xy[:,0])),range(n-max(xy[:,1])))),np.int16)
            assert len(sh)>0
            self.shape.append(xy);self.shift.append(sh)
            self.pos.append((sh[:,0:1]+xy[:,0])*n+sh[:,1:2]+xy[:,1])
        self.total=sum(map(len,self.shape))
        self.vv=np.zeros(n*n,np.float64);self.cover=[]
        for pos in self.pos:
            p=np.bincount(pos.ravel(),minlength=n*n)/len(pos)
            self.cover.append(p);self.vv+=p*(1.-p)
        self.p0=np.prod(1.-np.array(self.cover),axis=0)
    def count(self,mask):
        return [mask[p].sum(1,dtype=np.int16) for p in self.pos]

def mask_sigs(case,scopes):
    return [np.stack([v[i] for v in scopes],axis=1) for i in range(case.m)]

@dataclass
class Candidate:
    label: tuple
    mask: np.ndarray
    f: list
    def __post_init__(self):
        self.k=int(self.mask.sum());self.price=1/math.sqrt(self.k) if self.k else math.inf
    def normalized(self,e):
        noise=math.sqrt(self.k*e*(1.-e))
        return np.concatenate([(xi-xi.mean())*((1.-2*e)/(noise*math.sqrt(len(xi)))) for xi in self.f])

def stripe_candidate(case,a,b,p,w,phase):
    k=(a*case.yy+b*case.xx-phase)%p<w
    group=[]
    for xy,shift in zip(case.shape,case.shift,strict=True):
        hist=np.bincount((a*xy[:,0]+b*xy[:,1])%p,minlength=p)
        lookup=hist[((phase-np.arange(p)[:,None])+np.arange(w)[None,:])%p].sum(1,dtype=np.int16)
        group.append(lookup[(a*shift[:,0]+b*shift[:,1])%p])
    return Candidate(('phase',a,b,p,w,phase),k,group)

def periodic_pool(case):
    found={}
    for a,b in ((1,0),(0,1),(1,1),(1,-1),(1,2),(2,1),(1,-2),(2,-1)):
        for p in (3,4,5,7,9,11,13):
            for w in sorted({1,2,p//2}):
                for phase in range(p):
                    k=(a*case.yy+b*case.xx-phase)%p<w
                    if not 9<=k.sum()<case.n*case.n:continue
                    key=np.packbits(k).tobytes()
                    if key not in found:found[key]=stripe_candidate(case,a,b,p,w,phase)
    return list(found.values())

class Xor:
    def __init__(self):self.x=931694105391
    def next(self):
        self.x=(self.x^(self.x<<7))&((1<<64)-1)
        self.x^=self.x>>9
        return (self.x^(self.x>>32))&0xffffffff
    def unit(self):return self.next()*(1./4294967296.)

def old_ranks(case):
    n=case.n;L=n*n;rng=Xor()
    answer=[]
    def randomvec():return np.array([rng.unit() for _ in range(L)])
    for t in range(16):
        cutoff=(.12,.24,.44,.63)[t%4]
        bias=1. if t%3==0 else .60+np.minimum(.65,1.4*case.vv)
        z=randomvec()
        # z/(cutoff*bias) preserves membership of the original raw mask at threshold 1.
        answer.append((('random',t),-z/(cutoff*bias)))
    for j,axis in enumerate((case.yy,case.xx)):
        inner=case.xx if j==0 else case.yy
        for t in (1,2,3):
            # Extend/crop old halfspace in order; three rank orders within the boundary strip.
            for side in (1,-1):
                h=side*(t*n-4*axis.astype(float))
                for kk,tie in enumerate((inner/n,-inner/n,.4*randomvec())):
                    answer.append((('axis',j,t,side,kk),h+tie))
    for t in range(10):
        i=rng.next()%case.m;pos=case.pos[i]
        a=min(int(rng.unit()*len(pos)),len(pos)-1)
        b=min(int(rng.unit()*len(pos)),len(pos)-1)
        if a==b:continue
        ma=np.zeros(L,bool);ma[pos[a]]=True
        mb=np.zeros(L,bool);mb[pos[b]]=True
        score=(ma&~mb)*10. + (ma&mb)*5. - (mb&~ma)*4.
        for kk in range(3):
            answer.append((('contrast',i,t,kk),score+(randomvec() if kk else .25*case.vv)))
    return [(label,np.argsort(-z,kind='stable')) for label,z in answer]

def old_pool(case,ranks,k):
    found={}
    for label,order in ranks:
        mask=np.zeros(case.n**2,bool);mask[order[:k]]=True
        key=np.packbits(mask).tobytes()
        if key not in found:found[key]=Candidate(label,mask,case.count(mask))
    return list(found.values())

def greedy_score(pool,chosen,e):
    A=np.array([q.normalized(e) for q in pool])
    if not chosen.size:chosen=np.zeros((0,A.shape[1]))
    raw=(A*A).sum(1)
    if len(chosen):
        cross=A@chosen.T
        # Joint normalized covariance increment (Schur complement).
        raw-=np.sum(cross*np.linalg.solve(np.eye(len(chosen))+chosen@chosen.T,cross.T).T,axis=1)
    ranks=.5*np.log1p(np.maximum(0.,raw))/np.array([q.price for q in pool])
    return ranks,A

def family(case,period,cardinalities=None):
    choices=[];chosen=np.array([]);sizes=[]
    if period:pool=periodic_pool(case)
    else:ranks=old_ranks(case)
    seen=set()
    for t in range(3):
        if not period:pool=old_pool(case,ranks,cardinalities[t])
        if not pool:return choices,sizes
        value,A=greedy_score(pool,chosen,case.e)
        for i,q in enumerate(pool):
            if np.packbits(q.mask).tobytes() in seen:value[i]=-np.inf
        i=int(np.argmax(value));assert np.isfinite(value[i]);q=pool[i]
        sizes.append(len(pool));seen.add(np.packbits(q.mask).tobytes())
        choices.append(dict(mask=np.flatnonzero(q.mask).tolist(),label=q.label,k=q.k,rank_nats_per_cost=float(value[i])))
        chosen=A[[i]] if not chosen.size else np.vstack((chosen,A[i]))
    return choices,sizes

def dig_plan(c):
    z=np.array([1.])
    scores=[]
    for p in range(c.n*c.n):
        support=np.array(c.cover)[:,p]
        hist=z
        for h in support:
            hist=np.convolve(hist,[1-h,h])
        val=float(ent(hist))/math.log(2)
        scores.append((val,c.p0[p]*(1-c.p0[p]),-p))
    score=max(scores);return -score[2]

def plan(data):
    c=Public(data)
    phase,n=family(c,True)
    sizes=[q['k'] for q in phase]
    old,m=family(c,False,sizes)
    d=dig_plan(c)
    cost=sum(1/math.sqrt(k) for k in sizes)
    assert 0<cost<=1+1e-14 and len(phase)==len(old)==3 and [q['k'] for q in old]==sizes
    return dict(periodic=phase,other=old,dig=d,off=[],shapes=c.m,phase_pool=n,other_pool=m,cost=cost)

def ent(x,axis=None):
    a=np.where(x>0,x,1.)
    return -np.sum(x*np.log(a),axis=axis)

class Counts:
    def __init__(self,sigs):
        self.sigs=sigs
        self.steps=[]; self.front=[];self.offset=[];self.op=0
        prev=np.ones((1,)*sigs[0].shape[1],np.float64)
        low=np.zeros(prev.ndim,np.int32)
        self.front.append(prev)
        for sig in sigs:
            mn=sig.min(0);mx=sig.max(0)
            v,inv,count=np.unique(sig-mn,axis=0,return_inverse=True,return_counts=True)
            v=v.astype(np.int32)
            weights=count/len(sig)
            nxt=np.zeros(tuple(np.array(prev.shape)+mx-mn),np.float64)
            self.steps.append((v,inv,weights))
            for key,p in zip(v,weights,strict=True):
                t=tuple(slice(k,k+l) for k,l in zip(key,prev.shape,strict=True))
                nxt[t]+=prev*p
            self.op+=int(prev.size)*len(v)
            prev=nxt;low+=mn
            self.front.append(prev.copy());self.offset.append(mn)
        self.low=low;self.mass=prev
        assert abs(self.mass.sum()-1)<2e-13 and self.mass.min()>=0
    def posterior(self,L):
        # Reverse the same exact independent-signature convolution.
        back=L;norm=float(np.sum(self.mass*L))
        assert norm>0
        answer=[]
        for i in reversed(range(len(self.steps))):
            x=self.front[i];v,inv,w=self.steps[i]
            next_back=np.zeros(x.shape)
            marginal=np.zeros(len(v))
            for j,(key,p) in enumerate(zip(v,w,strict=True)):
                t=tuple(slice(k,k+l) for k,l in zip(key,x.shape,strict=True))
                b=back[t]
                marginal[j]=np.sum(x*b)/norm/len(inv)
                next_back+=b*p
            a=marginal[inv]
            assert abs(a.sum()-1)<3e-12
            answer.append(a)
            back=next_back
        return answer[::-1],norm

def mu(k,eps,v):
    return (k-v)*eps+v*(1.-eps)

def gauss(y,z,sd):
    # Includes all values of the pre-rounded real sample below 0.5 in reply zero.
    lo=(y-.5-z)/sd;hi=(y+.5-z)/sd
    return np.where(y==0,ndtr(hi),np.where(lo>0,ndtr(-lo)-ndtr(-hi),ndtr(hi)-ndtr(lo)))

def channel(line,k,e):
    if k==1:return np.identity(len(line)),np.array(line)
    z=mu(k,e,line)[:,None];sd=math.sqrt(k*e*(1.-e))
    high=math.ceil(float(z[-1,0])+10*sd)+1
    y=np.arange(high+1)[None,:]
    p=gauss(y,z,sd)
    p[:,-1]=ndtr((z[:,0]-(high-.5))/sd)
    assert np.max(np.abs(p.sum(axis=1)-1.))<6e-15 and np.min(p)>=0
    return p,y.ravel()

def info(C,ks,e):
    R=C.mass.copy();hc=0.
    for i,k in enumerate(ks):
        y=range(int(C.low[i]),int(C.low[i])+C.mass.shape[i])
        Z,_=channel(np.array(y),k,e)
        count=C.mass.sum(axis=tuple(j for j in range(len(ks)) if j!=i))
        hc+=np.dot(count,ent(Z,axis=1))
        R=np.moveaxis(np.tensordot(R,Z,axes=(i,0)),-1,i)
    assert abs(R.sum()-1.)<2e-13
    return float(max(0.,ent(R)-hc)/math.log(2))

def likelihood(C,ks,e,reply):
    shape=C.mass.shape;y=np.ones(shape)
    for i,(k,r) in enumerate(zip(ks,reply,strict=True)):
        x=C.low[i]+np.arange(shape[i])
        if k==1:z=np.array(x==r,float)
        else:z=gauss(r,mu(k,e,x),math.sqrt(k*e*(1-e)))
        extend=[1]*len(ks);extend[i]=len(z)
        y*=z.reshape(extend)
    return y

def field_bounds(sigs,ks,e):
    lows=[]
    for i,k in enumerate(ks):
        cols=[s[:,i] for s in sigs];lo=np.array([min(v) for v in cols],dtype=int)
        h=[np.bincount(np.asarray(x,dtype=int)-l)/len(x) for x,l in zip(cols,lo,strict=True)]
        h=[z/z.sum() for z in h]
        count=np.array([1.])
        n=len(h);front=[count];tail=[None]*n
        for b in h:
            count=np.convolve(count,b);front.append(count)
        rest=np.array([1.])
        for j in reversed(range(n)):
            tail[j]=rest;rest=np.convolve(rest,h[j])
        line=np.arange(len(count))+lo.sum()
        Z,_=channel(line,k,e)
        hy=ent(count@Z)
        a=[]
        for j in range(n):
            others=np.convolve(front[j],tail[j])
            conditional=np.stack([others@Z[x:x+len(others)] for x in range(len(h[j]))])
            x=(hy-np.dot(h[j],ent(conditional,axis=1)))/math.log(2)
            a.append(max(0.,float(x)))
        lows.append(a)
    lower=float(np.sum(np.max(lows,axis=0)))
    return lower,lows

def get_counts(c,actions):
    a=[]
    for x in actions:
        z=np.zeros(c.n**2,bool);z[x]=True
        assert z.sum()==len(x)
        a.append(c.count(z))
    return mask_sigs(c,a)

def position_metrics(post,truth):
    q=np.array([p[x] for p,x in zip(post,truth,strict=True)])
    logloss=float(np.mean(-np.log(np.maximum(1e-300,q))))
    brier=float(np.mean([np.dot(p,p)-2*p[x]+1 for p,x in zip(post,truth,strict=True)]))
    return [logloss,brier,float(q.mean())]

def sha(b):return hashlib.sha256(b).hexdigest()

def main():
    p=argparse.ArgumentParser();p.add_argument('cohort',type=Path);p.add_argument('out',type=Path)
    a=p.parse_args()
    a.out.mkdir(parents=True,exist_ok=False)
    rows=list(csv.DictReader((a.cohort/'cases.csv').open()))
    for u in rows:
        path=a.cohort/'public'/f"{u['file']}.txt"
        data=path.read_bytes();assert sha(data)==u['public_sha256']
        begin=time.process_time_ns();d=plan(data);d['cpu_ms']=(time.process_time_ns()-begin)/1e6
        (a.out/f"{u['file']}.json").write_text(json.dumps(d,separators=(',',':'),sort_keys=True)+'\n')
        print(u['file'],u['N'],u['M'],[q['k'] for q in d['periodic']],round(d['cpu_ms'],2),flush=True)

if __name__=='__main__':main()
