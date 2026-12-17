from survey_shared30 import (argparse,collections,hashlib,itertools,json,math,Path,bits,
    pub_read,propagate,qa_pair,disjoint_doubles,normal,exact_case)

def exact_public_worlds(P,C,allowed,obs,cap=3600):
    # Independent signature-count DFS in the raw public translations.
    m=len(P);ids=[list(bits(a)) for a in allowed];choice=[{} for _ in P]
    use=sorted(range(m),key=lambda i:(len(ids[i]),i))
    keys=tuple(v for v,x in obs);R=tuple(x for v,x in obs)
    for i in use:
        z=choice[i]
        for u in ids[i]:
            k=tuple((P[i][u]>>v)&1 for v in keys)
            z.setdefault(k,[]).append(u)
    rem_lo=[None]*(m+1);rem_hi=[None]*(m+1)
    rem_lo[m]=rem_hi[m]=(0,)*len(keys)
    for t in range(m-1,-1,-1):
        A=tuple(zip(*choice[use[t]].keys()))
        rem_lo[t]=tuple(v+min(x) for v,x in zip(rem_lo[t+1],A))
        rem_hi[t]=tuple(v+max(x) for v,x in zip(rem_hi[t+1],A))
    works=[];products=[];proof_visits=0
    def go(t,res):
        nonlocal proof_visits
        proof_visits+=1
        if len(works)>cap or proof_visits>50000:return
        if t==m:
            assert not any(res)
            for z in itertools.product(*products):
                p=[0]*m
                for i,f in enumerate(use):p[f]=P[f][z[i]]
                works.append(tuple(p))
                if len(works)>cap:return
            return
        for signature,Z in choice[use[t]].items():
            left=tuple(a-b for a,b in zip(res,signature))
            if any(x<l or x>h for x,l,h in zip(left,rem_lo[t+1],rem_hi[t+1])):continue
            products.append(Z);go(t+1,left);products.pop()
            if len(works)>cap or proof_visits>50000:return
    go(0,R)
    return works if len(works)<=cap and proof_visits<=50000 else None

def pad_or_new(n,f,k,AA,BB,C,allow,obs):
    A=set(AA);B=set(BB)
    assert len(A)==len(B) and len(A)<=k
    def rate(c):
        ret=0.
        for a,z in zip(allow,C):
            p=(a&z[c]).bit_count()/a.bit_count()
            ret+=p*(1-p)
        return ret
    common=sorted((v for v in range(n*n) if v not in A|B),key=lambda v:(rate(v),v))
    for v in common[:k-len(A)]:A.add(v);B.add(v)
    assert len(A)==len(B)==k
    def variance(v):
        q=allow[f]
        p=(q&C[f][v]).bit_count()/q.bit_count()
        return p*(1.-p)
    # Same-sized structurally unconstrained control: two distinct incidence masks, selected without true worlds.
    seq=sorted(range(n*n),key=lambda v:(-variance(v),rate(v)-variance(v),v))
    hardpool=[v for v in seq if v not in obs]
    # Two public high-probability contrast signs, avoiding a trivially repeated mask.
    a=hardpool[:k]
    if a:
        ref=C[f][a[0]]&allow[f]
        trans=sorted(hardpool,key=lambda v:(-(ref&(allow[f]^((C[f][v])&allow[f]))).bit_count(),
                                          -variance(v),v))
        b=trans[:k]
        if set(b)==set(a):
            b=hardpool[1:k+1]
    else:b=[]
    assert len(a)==len(b)==k
    return tuple(sorted(A)),tuple(sorted(B)),tuple(sorted(a)),tuple(sorted(b))

def fixed_policy_values(W,targets,As,eps):
    import numpy as np
    from functools import reduce
    mask=[sum(1<<x for x in z) for z in As]
    k=len(As[0])
    results={}
    allsup=[reduce(lambda x,y:x|y,row,0) for row in W]
    counts=np.array([[sum((p&z).bit_count() for p in w) for w in W] for z in mask])
    n=counts.max()+1
    sd=math.sqrt(k*eps*(1-eps))
    R=int(k*eps+(1-2*eps)*(n-1)+10*sd+3)
    L=np.array([normal(k*eps+(1.-2*eps)*i,sd,R) for i in range(n)])
    def compute(ids):
        labels,inv=np.unique(ids,return_inverse=True)
        rows={}
        p0=np.bincount(inv).max()/len(W)
        for i,j,name in ((0,0,'AA'),(0,1,'AB'),(1,1,'BB'),(2,3,'other')):
            N=np.zeros((len(labels),n,n))
            np.add.at(N,(inv,counts[i],counts[j]),1/len(W))
            D=np.einsum('gij,ia,jb->gab',N,L,L,optimize=True)
            assert abs(D.sum()-1.)<1e-9
            good=D.max(axis=0).sum()
            marginal=D.sum(axis=2)
            approx=marginal[:,:,None]*D.sum(axis=1)[:,None,:]/np.bincount(inv)[:,None,None]*len(W)
            arg=approx.argmax(axis=0)
            evalD=np.take_along_axis(D,arg[None,:,:],axis=0).sum()
            r=dict(accuracy=float(good),only_first=float(marginal.max(axis=0).sum()),
                   independent=float(evalD))
            if name=='AB':
                r['only_second']=float(D.sum(axis=1).max(axis=0).sum())
            rows[name]=r
        return dict(prior=float(p0),count=len(labels),arms=rows)
    results['target']=compute(targets)
    # Support keys can exceed np.int64, use coordinate-free Python IDs before array operations.
    mp={v:i for i,v in enumerate(sorted(set(allsup)))}
    results['whole']=compute([mp[v] for v in allsup])
    return results

def public_paired_values(data):
    files=[]
    for group in ('tape-shape-small2','tape-shape-small3','tape-factor-natural'):
        files+=sorted((data/'run'/group).glob('*.0.pub'))[:(4 if group.startswith('tape-shape') else 8)]
    for f in files:
        n,m,eps,P,C,T=pub_read(f);base=[(1<<len(p))-1 for p in P];rows=[]
        if m>5:continue
        for d in (0,4,8,16):
            if d>len(T):continue
            obs=T[:d];seen={i for i,v in obs};allow=propagate(base,C,obs)
            opts=[]
            for target in range(m):
                if allow[target].bit_count()<2:continue
                for fun,k in [(qa_pair,1),(disjoint_doubles,2)]:
                    z=fun(target,n,allow,C,seen) if k==1 else fun(target,n,allow,C,P,seen)
                    if z:opts.append((z[0],target,z[1],z[2]))
            if not opts:continue
            v,i,A,B=max(opts,key=lambda z:(z[0],-z[1],z[2],z[3]))
            W=exact_public_worlds(P,C,allow,obs)
            if W is None:rows.append(dict(digs=d,mode='worlds_cap',chosen_field=i));continue
            assert W
            worlds=[x[i] for x in W]
            if len(set(worlds))<2:rows.append(dict(digs=d,mode='forced_group',chosen_field=i));continue
            # No future observations are inspected. Slightly larger asks are distinct price tiers.
            budgets=[]
            for k in (4,8,16):
                mks=pad_or_new(n,i,k,A,B,C,allow,seen)
                r=fixed_policy_values(W,worlds,mks,eps)
                budgets.append(dict(k=k,masks=mks,result=r))
            rows.append(dict(digs=d,mode='complete',worlds=len(W),field=i,variance=v,
                             proposed=[A,B],tiers=budgets))
        print(json.dumps(dict(name=f.parent.name,case=f.stem,public_sha=hashlib.sha256(f.read_bytes()).hexdigest(),
                              n=n,m=m,eps=eps,rows=rows),separators=(',',':')),flush=True)

def clipping_witness():
    # Equal unrounded mean difference (zero), identical k, different nuisance levels.
    # The finite sums use true lower clamp; distinct TV excludes a pure cancellation claim.
    def dif(mu):
        p=normal(mu,math.sqrt(2*.2*.8),20);z=collections.defaultdict(float)
        for i,x in enumerate(p):
            for j,y in enumerate(p):z[i-j]+=x*y
        return z
    a,b=dif(.4),dif(1.6)
    tv=sum(abs(a[z]-b[z]) for z in a)/2
    assert tv>.05
    return tv


def decoder_unit():
    n=10
    def rr(y,x,h,w):return tuple((y+i)*n+x+j for i in range(h) for j in range(w))
    def mask(x):return sum(1<<p for p in x)
    A,B=rr(1,1,2,2),rr(1,3,2,2)
    U=(mask(rr(6,1,2,4)),mask(rr(1,1,2,4)))
    T=(mask(A),mask(B))
    worlds=[((T[i],U[j]),i) for i,j in itertools.product(range(2),repeat=2)]
    W=[x[0] for x in worlds];ids=[x[1] for x in worlds]
    for eps in [0.01,0.06,0.12,0.20]:
        direct=exact_case(n,worlds,[.25]*4,mask(A),mask(B),eps)
        compound=fixed_policy_values(W,ids,[A,B,A,B],eps)
        for arm in ('AA','AB','BB'):
            a=direct['costs'][arm]
            b=compound['target']['arms'][arm]
            c=compound['whole']['arms'][arm]
            assert abs(a['target_accuracy']-b['accuracy'])<2e-13
            assert abs(a['false_independent_accuracy']-b['independent'])<2e-13
            assert abs(a['support_accuracy']-c['accuracy'])<2e-13
    return 36

def value_main():
    p=argparse.ArgumentParser()
    p.add_argument('data',type=Path)
    a=p.parse_args()
    print(json.dumps(dict(clipping_TV=clipping_witness(),decoder_equal_checks=decoder_unit()),separators=(',',':')),flush=True)
    public_paired_values(a.data)
if __name__=='__main__':value_main()
