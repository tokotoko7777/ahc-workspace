#!/usr/bin/env python3
"""Native old question trace, invented hidden permutation and Gaussian noises."""
import argparse,json,hashlib,math,subprocess,sys
from pathlib import Path
import numpy as np
from scipy.optimize import linear_sum_assignment
from layout_risk22 import obs,parse_pub,parse_place
from retained_mass_ref22 import detlo,retained,improve_retained
from posterior_surrogates22 import permutations,truth_action

SLOTS=(1600,2400,3200,4800,6400,8200)
HORIZON=math.log(1e3)
TOP=64
SUPPORT=128

def seed_for(tag):
    return int.from_bytes(hashlib.sha256(("ahc022-mid-replay-20261217/v1/"+tag).encode()).digest()[:8],"big")

def offsets(d):
    f=[]
    for m in range(4):
        for y in range(-m,m+1):
            x=m-abs(y);f.append((y,x))
            if x:f.append((y,-x))
    assert 0<d<=len(f)
    return f[:d]

def make_layout(T,S,offs):
    U=np.unique(T)
    levels=np.searchsorted(U,T)
    p=np.array([obs(int(t),S) for t in U])
    logs=np.log(np.maximum(1e-280,p))
    u=np.sqrt(p); D=-np.log(np.clip(u@u.T,1e-240,1.))
    np.fill_diagonal(D,0.)
    prices=np.array([100*(10+abs(y)+abs(x)) for y,x in offs])
    return levels,p,logs,D,prices

def native(exe,public):
    (L,N,S),pos,sha=parse_pub(public)
    seed=seed_for("large/"+public.stem)
    rng=np.random.default_rng(seed)
    P=rng.permutation(N)
    noise=np.rint(rng.normal(0,S,10000)).astype(np.int64)
    binary=Path(exe).resolve()
    with subprocess.Popen([binary],stdin=subprocess.PIPE,stdout=subprocess.PIPE,
                          stderr=subprocess.PIPE,bufsize=0) as p:
        try:
            p.stdin.write(public.read_bytes());p.stdin.flush()
            grid=np.array([tuple(map(int,p.stdout.readline().split())) for _ in range(L)],dtype=np.int64)
            assert grid.shape==(L,L) and grid.min()>=0 and grid.max()<=1000
            raw=b"".join((" ".join(map(str,r))+"\n").encode() for r in grid)
            layout_sha=hashlib.sha256(raw).hexdigest()
            arrange=[]
            while True:
                r=p.stdout.readline()
                assert r
                if r.startswith(b"#"):continue
                a,y,x=map(int,r.split())
                if (a,y,x)==(-1,-1,-1):break
                assert 0<=a<N and -L<y<L and -L<x<L and len(arrange)<10000
                j,k=pos[P[a]]
                out=int(np.clip(grid[(j+y)%L,(k+x)%L]+noise[len(arrange)],0,1000))
                arrange.append((a,y,x,out))
                p.stdin.write((str(out)+"\n").encode());p.stdin.flush()
            guess=np.array([int(p.stdout.readline()) for _ in range(N)])
            assert sorted(guess)==list(range(N))
            assert p.wait(timeout=5)==0
        finally:
            if p.poll() is None:p.kill();p.wait()
    d=23 if S>220 else 17
    offs=offsets(d)
    loc={q:i for i,q in enumerate(offs)}
    trace=[(i,loc[y,x],a) for i,y,x,a in arrange]
    T=np.array([[grid[(int(y)+dy)%L,(int(x)+dx)%L] for dy,dx in offs] for y,x in pos])
    assert len(trace)>=9*N
    summary=dict(case=public.stem,L=L,N=N,S=S,seed=str(seed),public_sha=sha,layout_sha=layout_sha,
          fifo_sha=hashlib.sha256(json.dumps(trace,separators=(",",":")).encode()).hexdigest(),
          final_wrong=int(np.count_nonzero(P!=guess)),actual_q=len(trace),native_prediction=list(map(int,guess)))
    return T,S,offs,P,trace,summary

def fitted(C,need_next=False):
    n=len(C)
    r,p=linear_sum_assignment(C)
    assert np.array_equal(r,np.arange(n))
    raw=C[:,p]-C[np.arange(n),p,None]
    F=raw.copy()
    for k in range(n):
        F=np.minimum(F,F[:,k,None]+F[None,k,:])
    v=F.min(0)
    red=raw+v[:,None]-v[None,:]
    assert red.min()>-1e-7
    W=np.exp(-red.astype(np.longdouble));np.fill_diagonal(W,0)
    gap=np.maximum(raw+F.T,0.)
    if not need_next:return p,red,W,gap
    R=red.astype(np.float64)
    np.fill_diagonal(R,0.)
    R=np.maximum(R,0.)
    hop=np.broadcast_to(np.arange(n),(n,n)).copy()
    for k in range(n):
        trial=R[:,k,None]+R[None,k,:]
        good=trial<R-1e-10
        hop=np.where(good,hop[:,k,None],hop)
        R[good]=trial[good]
    return p,red,W,gap,hop

def get_cycles(red,gap,hop):
    n=len(red)
    S=set()
    for i in range(n):
        for j in range(i):
            if red[i,j]+red[j,i]<28:S.add((j,i))
    for h in np.argsort(gap.ravel(),kind="stable"):
        i,j=divmod(int(h),n)
        if i==j:continue
        if gap[i,j]>=28:break
        c=[i,j]; at=j
        while at!=i:
            at=int(hop[at,i])
            if at==i:break
            if at in c:break
            c.append(at)
        if at!=i:continue
        shift=c.index(min(c))
        c=tuple(c[shift:]+c[:shift])
        assert len(set(c))==len(c)
        w=sum(red[u,v] for u,v in zip(c,c[1:]+c[:1]))
        assert abs(w-gap[i,j])<1e-6,(c,w,gap[i,j])
        S.add(c)
    ranked=sorted((max(0.,sum(red[a,b] for a,b in zip(c,c[1:]+c[:1]))),c) for c in S)
    return ranked[:SUPPORT]

def feasible_list(red,gap,hop):
    n=len(red)
    cycles=get_cycles(red,gap,hop)
    states=[(0.,0,())]
    for k,(w,c) in enumerate(cycles):
        mask=sum(1<<z for z in c)
        # Dropping a state beyond top64 cannot suppress a later better descendant:
        # costs only rise when another disjoint cycle is added.
        both=states+[(v+w, used|mask, old+(k,)) for v,used,old in states if not used&mask]
        states=sorted(both,key=lambda r:(r[0],r[2]))[:TOP]
    perms=np.tile(np.arange(n),(len(states),1))
    for j,(_,_,ks) in enumerate(states):
        for k in ks:
            c=cycles[k][1];perms[j,list(c)]=list(c[1:]+c[:1])
    assert len(set(map(tuple,perms)))==len(perms)
    return perms,len(cycles)

def acquisition(pi,rel,W,layout,baseline):
    zcho,p,logs,H,fees=layout
    physical=pi[rel]
    n,d=zcho.shape
    k=len(rel)
    raw=np.prod((W+np.eye(n,dtype=np.longdouble))[np.arange(n),rel],1)
    weight=np.array(raw/raw.sum(),dtype=np.float64)
    mismatch=(physical[:,None,:]!=physical[None,:,:]).sum(2)
    G=.8**mismatch
    factor_base=float(G[0]@weight)
    cindex=zcho[physical]
    prior_row=np.zeros((n,d,len(p)))
    for j in range(k):
        ii,bb=np.indices((n,d))
        np.add.at(prior_row,(ii,bb,cindex[j]),weight[j])
    bc=.5*np.einsum("ibx,iby,xy->ib",prior_row,prior_row,H,optimize=True)
    i0,b0=map(int,baseline)
    samefee=np.tile(fees[None,:]==fees[b0],(n,1))
    flat=np.flatnonzero(samefee)
    descending=flat[np.argsort(-bc.ravel()[flat],kind="stable")]
    if len(descending)==0:raise AssertionError()
    best_bc=tuple(map(int,np.unravel_index(descending[0],(n,d))))
    queries=[tuple(map(int,np.unravel_index(t,(n,d)))) for t in descending[:8]]
    if (i0,b0) not in queries:queries.append((i0,b0))
    def util(q):
        i,b=q
        group=cindex[:,i,b]
        cells,ii=np.unique(group,return_inverse=True)
        types=len(cells)
        I=[int(np.where(ii==j,weight,-1.).argmax()) for j in range(types)]
        potential=np.zeros((k,types))
        for j in range(types):
            take=ii==j
            potential[:,j]=G[:,take]@weight[take]
        pred=(np.log(weight[I])[:,None]+logs[cells]).argmax(0)
        a=(potential[I]@p[cells])[pred,np.arange(1001)]
        return float(a.sum())
    V={t:util(t) for t in queries}
    best_value=max(queries,key=lambda t:(V[t],bc[t],-t[0],-t[1]))
    return dict(price=int(fees[b0]),choices=len(queries),bc=V[best_bc],legacy=V[(i0,b0)],
                exact_shortlist=V[best_value],baseline_factor=factor_base,
                bc_changes=int(best_bc!=(i0,b0)),utility_changes=int(best_value!=best_bc),
                question_bc=best_bc,question_utility=best_value,question_legacy=(i0,b0))


def true_replay_value(C,layout,qs):
    sig,P,L,_,_=layout
    n=len(C)
    perms=permutations(n)
    E=C[np.arange(n)[None,:],perms].sum(1)
    E-=E.min()
    w=np.exp(-E); w/=w.sum()
    out={}
    for name,(i,b) in qs.items():
        cat=perms[:,i]
        best=np.array([np.where(cat==j,E,np.inf).argmin() for j in range(n)])
        V=E[best]
        factors=.8**((perms[best,None,:]!=perms[None,:,:]).sum(2))*w
        A=np.array([np.bincount(cat,weights=factors[j],minlength=n) for j in range(n)])
        T=sig[:,b]
        z=(V[:,None]-L[T]).argmin(0)
        out[name]=float((A@P[T])[z,np.arange(1001)].sum())
    return out

def audited(T,S,offs,truth,trace,memo,small=False):
    layout=make_layout(T,S,offs)
    sig,_,L,_,price=layout
    n=len(T)
    cost=np.zeros((n,n))
    if small:
        watch=[9*n,18*n,30*n,55*n,85*n,120*n]
    else:
        watch=list(range(9*n,10001,512))
    stops=set(q for q in watch if q<=len(trace))|{len(trace)}
    initial=None
    tab=[]
    for q,(i,b,v) in enumerate(trace,1):
        cost[i]-=L[sig[:,b],v]
        if q not in stops:continue
        _,j=linear_sum_assignment(cost)
        if initial is None:initial=j.copy()
        truth_gap=float(cost[np.arange(n),truth].sum()-cost[np.arange(n),j].sum())
        old_gap=float(cost[np.arange(n),initial].sum()-cost[np.arange(n),j].sum())
        pi,red,W,gap=fitted(cost)
        assert abs(cost[np.arange(n),pi].sum()-cost[np.arange(n),j].sum())<1e-8
        test=detlo(W)
        info=dict(q=q,final=(q==len(trace)),map_wrong=int(np.count_nonzero(pi!=truth)),
                  truth_gap=truth_gap,warm_wrong=int(np.count_nonzero(initial!=truth)),
                  warm_gap=old_gap,det_ok=(test is not None),list_n=0,retained_lower=None,
                  certified=False,true_in_list=None,eval=None)
        if test is not None:
            pi,rg,W,gg,hop=fitted(cost,True)
            rel,c=feasible_list(rg,gg,hop)
            val,z,lo=retained(W,rel)
            low,num=improve_retained(W,rel,z,lo)
            assert low+1e-15>=val
            inv=np.empty(n,dtype=np.int64);inv[pi]=np.arange(n)
            real=inv[truth]
            qualified=float(low)>=.9
            info.update(list_n=len(rel),cycles_generated=c,known=num,
                        retained_lower=float(low),plain_lower=float(val),certified=qualified,
                        true_in_list=bool(np.any(np.all(rel==real,1))))
            if small:
                A=W+np.eye(n,dtype=np.longdouble)
                PP=permutations(n)
                full=np.prod(A[np.arange(n),PP],1).sum()
                part=np.prod(A[np.arange(n),rel],1).sum()
                assert low<=part/full+1e-14
                info["exact_list_mass"]=float(part/full)
            if qualified and q<len(trace):
                info['eval']=val=acquisition(pi,rel,W,layout,trace[q][:2])
                if small:
                    val['full_map_expectation']=true_replay_value(cost,layout,{a:val['question_'+a] for a in ('bc','utility','legacy')})
        if q==len(trace) and 'native_prediction' in memo:
            orig=np.array(memo['native_prediction']);nll=float(cost[np.arange(n),orig].sum()-cost[np.arange(n),pi].sum())
            assert abs(nll)<1e-7,(memo['case'],nll)
            info['native_end_nll_delta']=nll
        tab.append(info)
    return dict(**memo,checkpoints=tab)

def small(pub,dump,replay=0):
    (L,N,S),pos,tag=parse_pub(pub)
    T,fees,e,b_sha,o=parse_place(dump,(L,N,S),pos)
    seed=seed_for(f"small/{pub.stem}/{replay}")
    rng=np.random.default_rng(seed)
    n=6+(int(pub.stem)%2)
    chosen=np.sort(rng.choice(N,n,replace=False))
    T=T[chosen]
    offs=[tuple(map(int,x)) for x in o]
    layout=make_layout(T,S,offs)
    sig,P,logs,H,fees=layout
    truth=rng.permutation(n)
    seq=rng.normal(0,S,120*n)
    seen=np.zeros((n,T.shape[1]),dtype=np.int64)
    C=np.zeros((n,n))
    trace=[]
    def take(i,b):
        z=int(np.clip(T[truth[i],b]+np.rint(seq[len(trace)]),0,1000))
        C[i]-=logs[sig[:,b],z]
        seen[i,b]+=1;trace.append((i,b,z))
    for i in range(n):
        for b in range(9):take(i,b)
    while len(trace)<len(seq):
        pi,red,W,g=fitted(C)
        weights=np.where(g<28,np.exp(-g),0.)
        risk=weights.sum(1)-1.
        choices=[]
        for i,r in enumerate(risk):
            if r<math.exp(-8.5):continue
            p=weights[i]/(1.+r)
            V=np.zeros(T.shape[1])
            for b in range(T.shape[1]):
                s=sig[pi,b]
                Q=H[s[:,None],s[None,:]]
                V[b]= (p@Q@p)/(fees[b]*(1.+.32*seen[i,b]))
            b=int(V.argmax())
            if V[b]>0.:choices.append((float(r),i,b))
        if not choices:break
        for r,i,b in sorted(choices,key=lambda x:(-x[0],x[1],x[2])):
            if len(trace)<len(seq):take(i,b)
    return T,S,offs,truth,trace,dict(case=pub.stem,replay=replay,L=L,N=n,S=S,
        seed=str(seed),public_sha=tag,layout_sha=b_sha,final_wrong=int(np.count_nonzero(linear_sum_assignment(C)[1]!=truth)),actual_q=len(trace))

def main():
    p=argparse.ArgumentParser()
    p.add_argument('fixtures',type=Path)
    p.add_argument('binary',type=Path)
    p.add_argument('--mode',choices=['small','large'],required=True)
    p.add_argument('--limit',type=int,default=12)
    p.add_argument('--case')
    p.add_argument('--emit-record',action='store_true')
    p.add_argument('--replay-record-json',action='store_true')
    a=p.parse_args()
    if a.replay_record_json:
        import base64,zlib
        memo=json.loads(sys.stdin.read())
        n,q=memo['N'],memo['actual_q'];d=23 if memo['S']>220 else 17
        data=np.frombuffer(zlib.decompress(base64.b64decode(memo.pop('record'))),dtype='<u2').astype(np.int64)
        s=memo['S']
        if memo['record_format'].startswith('v2:'):
            T=data[:n*d].reshape(n,d)
            ii,bb=data[n*d:]//d,data[n*d:]%d
            assert len(ii)==q and (ii<n).all()
            rng=np.random.default_rng(int(memo['seed']))
            t=rng.permutation(n)
            noise=np.rint(rng.normal(0,s,10000))[:q]
            zz=np.clip(T[t[ii],bb]+noise,0,1000).astype(np.int64)
            trace=np.stack((ii,bb,zz),1)
        else:
            assert s==data[0]
            t,rem=data[1:n+1],data[n+1:]
            T=rem[:n*d].reshape(n,d);trace=rem[n*d:].reshape(q,3)
        fifo=hashlib.sha256(json.dumps(trace.tolist(),separators=(',',':')).encode()).hexdigest()
        assert fifo==memo['fifo_sha']
        result=audited(T,s,offsets(d),t,trace,{k:v for k,v in memo.items() if k not in ('checkpoints','record_format')})
        print(json.dumps(result,separators=(',',':')))
        return
    paths=[f for f in sorted((a.fixtures/'public').glob('*.txt')) if not a.case or f.stem==a.case]
    assert paths
    for f in paths[:a.limit]:
        if a.mode=='small':
            for r in range(2):
                v=small(f,a.fixtures/'board-1'/(f.stem+'.out'),r)
                print(json.dumps(audited(*v,small=True),separators=(',',':')),flush=True)
        else:
            v=native(a.binary,f)
            s=audited(*v)
            if a.emit_record:
                import base64,zlib
                T,S,off,truth,trace,_=v
                raw=np.array([S,*truth,*T.ravel(),*np.array(trace).ravel()],dtype='<u2').tobytes()
                s['record']=base64.b64encode(zlib.compress(raw,9)).decode()
                s['record_format']='zlib little-endian u16: S,truth[N],T[N*d],trace[actual_q][3] (row,offset,value); canonical offsets'
            print(json.dumps(s,separators=(',',':')),flush=True)
if __name__=='__main__':main()
