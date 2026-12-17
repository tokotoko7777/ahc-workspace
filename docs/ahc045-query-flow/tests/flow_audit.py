"""Independent post-run evidence checks. True coordinates are read only here, offline."""
from collections import defaultdict
import hashlib,csv,re,sys,math
from verify_path_certificate import mst
from independent import score
from validate_reuse import verify_late
FIELDS='early boundary small adapt late final reserve mandatory passive far_q far_solved near_q near_solved near_changes direct cat scored tree_q cut_count tree_changed small_us price_us tree_us core_q core_changes'.split()
def audit(data,out,err,full=True):
    n,m,Q,L,W=map(int,data.splitlines()[0].split())
    g=[int(s) for s in data.splitlines()[1].split()];assert len(g)==m
    xy=[tuple(map(int,z.split())) for z in data.splitlines()[n+2:]]
    split=out.splitlines();qn=split.index(b'!')
    asks=[tuple(map(int,v.split()[2:])) for v in split[:qn]]
    qs=list(map(set,asks));assert len(qs)==len(asks)<=Q
    tags=defaultdict(list)
    for x in err.splitlines():
        tag,_,val=x.partition(b' ');tags[tag].append(val)
    da=score(data,out)
    assert tags[b'Score']==[b'= '+str(da['score']).encode()]
    assert len(tags[b'D2_SOLVER_CPU'])==1
    old=verify_late(data,out,err)
    cover=sum(s for s in g if 2<=s<=L)
    good=tags[b'IRSCOPE']
    if good:assert good==[f'{cover} {int(cover>=400)}'.encode()]
    t=list(map(int,tags[b'IREARLY'][0].split())) if tags[b'IREARLY'] else [0]*5
    pre=[]
    if full:
        assert len(tags[b'IQINIT'])==1
        pre=list(map(int,tags[b'IQINIT'][0].split()))
        assert sorted(pre)==list(range(n))
    groups=[];trees=[];ownership={};k=qn+1
    for h,s in enumerate(g):
        S=set(map(int,split[k].split()))
        T=[tuple(sorted(map(int,r.split()))) for r in split[k+1:k+s]]
        k+=s;groups.append(S);trees.append(T)
        for a in S:ownership[a]=h
    assert k==len(split) and len(ownership)==n
    direct={frozenset(u) for u in qs}
    price=lambda E:sum(math.isqrt((xy[u][0]-xy[v][0])**2+(xy[u][1]-xy[v][1])**2) for u,v in E)
    def tree(S):return [(a,b) for a,b,w in mst(S,xy)]
    q_cache={}
    def reply(i):
        if i not in q_cache:
            assert 1<=i<=len(qs)
            q_cache[i]=tree(qs[i-1])
        return q_cache[i]
    def induce(i,S):
        assert S<=qs[i-1]
        E=[(a,b) for a,b in reply(i) if a in S and b in S]
        if len(E)+1==len(S):return E
        return None
    final_cert=set()
    # Every final small group must be exactly certified, direct or by any
    # recorded oracle response on a connected superset, not only estimated.
    todo={h for h,S in enumerate(groups) if 3<=len(S)<=L and frozenset(S) not in direct}
    for i,U in enumerate(qs,start=1):
        opts={ownership[u] for u in U}&todo
        for h in opts:
            S=groups[h]
            if S<=U and (t0:=induce(i,S)) is not None:
                assert {tuple(sorted(e)) for e in t0}==set(trees[h])
                todo.remove(h);final_cert.add(h)
    assert not todo
    assert old['subset_small']<=len(final_cert)
    assert da['exact_small']+len(final_cert)==da['eligible_small']
    v=dict.fromkeys(FIELDS,-1);v.update(early=t[0],final=qn)
    if tags[b'QFLOW']:
        u=list(map(int,tags[b'QFLOW'][0].split()));assert len(u)==len(FIELDS)
        v=dict(zip(FIELDS,u))
        assert v['early']==t[0] and v['final']==qn
        E,B,X,U,F,T=[v[s] for s in FIELDS[:6]]
        assert 0<=E<=B<=X<=U<=F<=T<=400
        rep=sum(len(u)!=len(set(u)) for u in asks)
        assert rep==0
        if v['direct'] or v['far_q'] or v['near_q'] or v['passive']:
            assert B+v['direct']+v['far_q']+v['near_q']==X
            assert v['mandatory']==v['direct']+v['far_solved']+v['near_solved']+v['passive']
        assert len(tags[b'QFTREE'])==v['tree_q']
        assert len(tags[b'QFPAIR'])==v['near_changes']
        assert len(tags[b'QFPACK'])==v['far_q']
        high=int(v['boundary']+v['mandatory'])
        if Q==400:assert high<=400
    changes=0;near_s=0;heavy=0;good_checks=0
    for z in tags[b'QFPACK']:
        i,*sizes=map(int,z.split());assert v['boundary']<i<=v['small']
        assert all(s>=3 for s in sizes) and sum(sizes)==len(qs[i-1])
        good_checks+=len(sizes)
    if tags[b'QFLOW']:assert good_checks==v['far_solved']
    for z in tags[b'QFPAIR']:
        i,a,b,x,y,u,w=map(int,z.split())
        assert v['boundary']<i<=v['small'] and 0<=a<m and 0<=b<m and a!=b
        U=sorted(qs[i-1])
        assert 0<=x<1<<len(U) and 0<=y<1<<len(U) and x!=y
        def sel(mask):return {a for j,a in enumerate(U) if mask>>j&1}
        X=sel(x);Y=sel(y);UC=set(U)
        assert len(X)==len(Y)==g[a] and len(U)-len(X)==g[b]
        assert (u in X)!=(w in X) and (u in Y)!=(w in Y)
        A,B=induce(i,Y),induce(i,UC-Y)
        assert A is not None and B is not None and sorted((u,w)) in [sorted(e) for e in reply(i)]
        old0=price(tree(X))+price(tree(UC-X));new0=price(A)+price(B)
        assert new0<=old0
        near_s+=old0-new0;changes+=1;heavy+=new0<old0
    shadows=[list(a) for a in trees]
    use=set();all_cut=0;shortcut=0;tree_gain=0
    for z in reversed(tags[b'QFTREE']):
        h,i,k,*pairs=map(int,z.split());S=qs[i-1]
        assert v['late']<i<=v['final'] and 0<=h<m and len(groups[h])>L
        assert len(S)==L and S<=groups[h] and not (S&use)
        use.update(S)
        P=[tuple(sorted(e)) for e in zip(pairs[::2],pairs[1::2],strict=True)]
        assert len(P)+1==len(S)
        assert {c for e in P for c in e}==S
        A=[(a,b) for a,b in shadows[h] if a in S and b in S]
        assert set(A)==set(reply(i)) and k==len(set(P)-set(A))
        g0=price(P)-price(A);assert g0>=0
        all_cut+=k;shortcut+=g0>0;tree_gain+=g0
        shadows[h]=[(a,b) for a,b in shadows[h] if a not in S or b not in S]+P
    if tags[b'QFLOW']:
        assert all_cut==v['cut_count']
        assert sum(asks[i] in asks[:i] or qs[i] in qs[:i] for i in range(v['late'],len(qs)))==0
    shadow=out
    if tags[b'QFTREE']:
        z=split[:qn+1];k=qn+1
        for i,h in enumerate(g):
            z.append(split[k]);k+=h
            z.extend(f'{a} {b}'.encode() for a,b in shadows[i])
        shadow=b'\n'.join(z)+b'\n'
        assert score(data,shadow)['score']==da['score']+tree_gain
    init=it_small=final=big_regret=0
    if full:
        k=0
        for h,s in enumerate(g):
            subset=pre[k:k+s];k+=s
            init+=price(tree(subset))
            if s<=L:it_small+=price(tree(subset))
            a=price(tree(groups[h]));final+=a
            if s>L:big_regret+=price(trees[h])-a
        assert da['score']-final==big_regret
        assert k==n
    early_hash=hashlib.sha256(b'\n'.join(split[:t[0]])).hexdigest()
    h0=hashlib.sha256(str(pre).encode()).hexdigest()
    rc=dict(**da,**old);rc['subset_small']=len(final_cert)
    rc.update(v)
    rc.update(cover=cover,scope=int(cover>=400),samples=t[1],active=t[2],ineq=t[3],early_us=t[4],initial=init,init_small=it_small,final_mst=final,big_regret=big_regret,
          initial_hash=h0,early_hash=early_hash,tree_gain=tree_gain,tree_positive=shortcut,near_gain=near_s,near_positive=heavy,
          shadow_score=da['score']+tree_gain,shadow_hash=hashlib.sha256(shadow).hexdigest(),
          solver_cpu=float(tags[b'D2_SOLVER_CPU'][0].decode()),output_sha=hashlib.sha256(out).hexdigest(),
          diag='; '.join(r.decode() for r in err.splitlines() if not r.startswith((b'IQINIT ',b'QFTREE ',b'QFPAIR ',b'QFPACK '))))
    return rc,shadow
