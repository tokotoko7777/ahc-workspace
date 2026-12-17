from layout_risk22 import parse_pub,parse_place,thermal,obs
import json,math
from pathlib import Path
import numpy as np

def one_cell_fixed(public,repair,uniform):
    LNS,xy,_=parse_pub(public)
    L,N,S=LNS
    t,fees,e,_,offs=parse_place(repair,LNS,xy)
    u,uf,eu,_,uo=parse_place(uniform,LNS,xy)
    assert np.array_equal(offs,uo) and np.array_equal(fees,uf)
    lines=repair.read_bytes().splitlines()
    amp=int(lines[0].split()[3])
    B=np.array([tuple(map(int,r.split())) for r in lines[-L:]],dtype=np.int64).ravel()
    def round_away(z):return math.floor(z+.5) if z>=0 else math.ceil(z-.5)
    palette=np.array([500+round_away(amp*(k/8.-1)) for k in range(17)],dtype=np.int32)
    assert len(np.unique(palette))==17
    Pxy=(xy[:,None,:]+offs[None,:,:])%L
    P=Pxy[:,:,0]*L+Pxy[:,:,1]
    fixed=set(P.ravel().tolist())
    actual=np.searchsorted(palette,B[list(fixed)])
    assert all((palette[actual]-B[list(fixed)])==0)
    C=np.full(L*L,-1,dtype=np.int32)
    C[list(fixed)]=actual
    H=np.array([obs(int(a),S) for a in palette])
    G=-np.log(np.clip(np.sqrt(H)@np.sqrt(H).T,1e-240,1.))
    np.fill_diagonal(G,0.)
    I,J=np.tril_indices(N,-1)
    U=P[I]; V=P[J]
    f=1100./fees
    target=math.log(1000.)
    def evaluate(X):
        pool=X@f
        best=(X/fees).max(1)
        rem=np.maximum(0.,target-2*X[:,:9].sum(1))
        assert np.all(best>0.)
        return pool,rem/best
    K=G[C[U],C[V]]
    # Metrics as in the current layout guard and a different actionable-probe proxy.
    def row_sum(pool):
        a=np.full(N,np.inf)
        np.minimum.at(a,I,pool);np.minimum.at(a,J,pool)
        return (float(a.min()),float(np.sum(1/np.maximum(a,1e-9))))
    def top12(v):
        return float(np.partition(v,-12)[-12:].mean())
    _,_,um=thermal(u,S,fees,9)
    lo_pool,hi_debt=row_sum(um['pool'])
    minpool=.97*lo_pool
    maxdebt=1.01*hi_debt
    pool_base,R_base=evaluate(K)
    old_lo,old_debt=row_sum(pool_base)
    if old_lo+1.e-12 < minpool or old_debt >maxdebt+1.e-10:
        raise ValueError(('baseline guard drift',str(public),old_lo,minpool,old_debt,maxdebt))
    support=set()
    # Identical *frozen* proposal cells for both objectives.
    p_lo=sorted(range(len(K)),key=lambda p:(pool_base[p],p))[:6]
    r_hi=sorted(range(len(K)),key=lambda p:(-R_base[p],p))[:6]
    for p in sorted(set(p_lo)|set(r_hi)):
        orders=np.argsort(-K[p]/fees,kind='stable')[:3]
        for j in orders:
            support.add(int(U[p,j]));support.add(int(V[p,j]))
    r_lookup={}
    nd={}
    for cell in sorted(support):
        a,di=(U==cell).nonzero()
        b,dj=(V==cell).nonzero()
        rows=np.r_[a,b];cols=np.r_[di,dj]
        others=np.r_[V[a,di],U[b,dj]]
        uni,inv=np.unique(rows,return_inverse=True)
        assert len(set(zip(rows,cols)))==len(rows)
        r_lookup[cell]=(uni,inv,cols,others)
        y,x=divmod(cell,L)
        nd[cell]=[(y-1)%L*L+x,(y+1)%L*L+x,y*L+(x-1)%L,y*L+(x+1)%L]
    def energy(arr):
        arr=arr.reshape(L,L)
        return sum(int(((arr-np.roll(arr,1,axis=ax))**2).sum()) for ax in range(2))
    assert energy(B)==e
    def stage(label,rounds):
        k=K.copy();b=B.copy();ix=C.copy()
        E=e;aa=pool_base.copy();rr=R_base.copy()
        offers=good=active=0
        def score(a,r):
            return top12(1/a) if label=='pool' else top12(r)
        before=score(aa,rr)
        for _ in range(rounds):
            curr=score(aa,rr); best=curr; accepted=None
            for cell in sorted(support):
                old=ix[cell]
                near=b[nd[cell]]
                oldval=palette[old]
                for nex in (old-1,old+1):
                    if not 0<=nex<len(palette):continue
                    v=palette[nex]
                    diff=int(np.sum(((v-near)**2-(oldval-near)**2)))
                    offers+=1
                    if E+diff>e or E+diff < .99*eu:continue
                    a,inv,col,other=r_lookup[cell]
                    m=k[a,:].copy()
                    # Each cell is unique for a given pair/offset, and overwrites its full contribution.
                    m[inv,col]=G[nex,ix[other]]
                    if not np.all((m/fees).max(1)>0.):continue
                    pa,pr=evaluate(m)
                    qa,qr=aa.copy(),rr.copy()
                    qa[a]=pa;qr[a]=pr
                    pmin,pdebt=row_sum(qa)
                    if pmin+1.e-12<minpool or pdebt>maxdebt+1.e-10:continue
                    good+=1
                    s=score(qa,qr)
                    if s<best-1.e-11*max(1.,curr):
                        best=s;accepted=(cell,nex,a,m,qa,qr,diff)
            if accepted is None:break
            cell,nex,a,m,aa,rr,diff=accepted
            ix[cell]=nex;b[cell]=palette[nex]
            k[a,:]=m;E+=diff;active+=1
            rx=G[ix[U],ix[V]]
            assert np.max(abs(rx-k))<2e-15 and energy(b)==E
        return dict(offered=offers,feasible=good,accepted=active,E=E,
                    objective_after=score(aa,rr),objective_before=before,
                    pool_tail=top12(1/aa),debt_tail=top12(rr),max_debt=float(rr.max()),row_guard=row_sum(aa))
    return dict(case=public.stem,L=L,N=N,S=S,E=e,uniform_E=eu,support=len(support),
      base=dict(pool_tail=top12(1/pool_base),debt_tail=top12(R_base),max_debt=float(R_base.max()),row_guard=row_sum(pool_base)),
      pool=stage('pool',4),rate=stage('rate',4))

def one_cell_main():
    for f in sorted(Path('public').glob('*.txt')):
      name=f.stem+'.out'
      print(json.dumps(one_cell_fixed(f,Path('board-1')/name,Path('board-2')/name)))
if __name__=='__main__':one_cell_main()
