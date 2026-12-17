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
    late_verified=verify_late(data,out,err)
    cover=sum(s for s in g if 2<=s<=L)
    good=tags[b'IRSCOPE']
    if good:assert good==[f'{cover} {int(cover>=400)}'.encode()]
    early_info=list(map(int,tags[b'IREARLY'][0].split())) if tags[b'IREARLY'] else [0]*5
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
    assert late_verified['subset_small']<=len(final_cert)
    assert da['exact_small']+len(final_cert)==da['eligible_small']
    v=dict.fromkeys(FIELDS,-1);v.update(early=early_info[0],final=qn)
    if tags[b'QFLOW']:
        u=list(map(int,tags[b'QFLOW'][0].split()));assert len(u)==len(FIELDS)
        v=dict(zip(FIELDS,u))
        assert v['early']==early_info[0] and v['final']==qn
        E,B,X,U,F,T=[v[s] for s in FIELDS[:6]]
        assert 0<=E<=B<=X<=U<=F<=T<=400
        rep=sum(len(u)!=len(set(u)) for u in asks)
        assert rep==0
        if v['direct'] or v['far_q'] or v['near_q'] or v['passive']:
            assert B+v['direct']+v['far_q']+v['near_q']==X
            assert v['mandatory']==v['direct']+v['far_solved']+v['near_solved']+v['passive']
        assert len(tags[b'QFTREE'])+len(tags[b'QFDEL'])==v['tree_q']
        assert len(tags[b'QFCORE'])+len(tags[b'QFREPART'])+len(tags[b'QFTHREE'])==v['core_changes']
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
    shadow_groups=[]
    at=qn+1
    for h in g:
        shadow_groups.append(list(map(int,split[at].split())))
        at+=h
    core_gain=0
    core_positive=0
    def path_has(E,old,new):
        old,new=tuple(sorted(old)),tuple(sorted(new))
        if old==new:return True
        a,b=old
        adj=defaultdict(list)
        for x,y in E:adj[x].append(y);adj[y].append(x)
        stk=[(a,-1,False)]
        while stk:
            x,p,h=stk.pop()
            if x==b:return h
            for y in adj[x]:
                if y!=p:stk.append((y,x,h or tuple(sorted((x,y)))==new))
        return False
    forced=0
    for z in reversed(tags[b'QFREPART']):
        i,a,b,x0,y0,u,w=map(int,z.split())
        assert v['late']<i<=v['final'] and g[a]>=2 and g[b]>=2 and a!=b
        U=sorted(qs[i-1]); UC=set(U)
        def sel(mask):return {x for j,x in enumerate(U) if mask>>j&1}
        X,Y=sel(x0),sel(y0);assert X!=Y
        assert len(X)==len(Y)==g[a] and len(U)-len(X)==g[b] and UC==set(shadow_groups[a])|set(shadow_groups[b])
        assert Y==set(shadow_groups[a]) and UC-Y==set(shadow_groups[b])
        assert (u in X)!=(w in X) and (u in Y)!=(w in Y)
        assert tuple(sorted((u,w))) in reply(i)
        assert set(induce(i,Y))==set(shadows[a]) and set(induce(i,UC-Y))==set(shadows[b])
        new=price(shadows[a])+price(shadows[b])
        for h,S in [(a,X),(b,UC-X)]:
            assert len(S)<3 or any(S<=Z and induce(j,S) is not None for j,Z in enumerate(qs[:i-1],start=1))
            shadows[h]=tree(S);shadow_groups[h]=sorted(S)
        gained=price(shadows[a])+price(shadows[b])-new
        assert gained>=0
        core_gain+=gained;core_positive+=gained>0;forced+=gained
    three_gain=0;three_changes=0
    for z in reversed(tags[b'QFTHREE']):
        i,a,b,c,x,y,w,r,s0,t,u,v0,v1,v2=map(int,z.split())
        # Last four fields are endpoints of both removed edges.
        J=[a,b,c];old_masks=[x,y,w];new_masks=[r,s0,t]
        assert v['late']<i<=v['final'] and len(set(J))==3 and all(g[h]>=2 for h in J)
        U=sorted(qs[i-1])
        def sel(mask):return {w for j,w in enumerate(U) if mask>>j&1}
        old=[sel(B) for B in old_masks];new=[sel(B) for B in new_masks]
        assert old!=new and all(len(O)==len(N)==g[h] for h,O,N in zip(J,old,new,strict=True))
        assert set().union(*old)==set(U)==set().union(*new) and sum(map(len,old))==len(U)
        own={w:h for h,O in enumerate(old) for w in O}
        E=[tuple(sorted((u,v0))),tuple(sorted((v1,v2)))]
        pairs=[tuple(sorted((own[a],own[b]))) for a,b in E]
        assert pairs[0]!=pairs[1] and all(a!=b for a,b in pairs)
        assert set(E)<=set(reply(i))
        removed=set(E)
        use=set()
        before=0;after=0
        for h,O,N in zip(J,old,new,strict=True):
            assert N==set(shadow_groups[h])
            assert len(O)<3 or any(O<=Z and induce(j,O) is not None for j,Z in enumerate(qs[:i-1],start=1))
            part=induce(i,N);assert part is not None and set(part)==set(shadows[h])
            use.update(part);after+=price(part)
            shadow_groups[h]=sorted(O);shadows[h]=tree(O);before+=price(shadows[h])
        assert use==set(reply(i))-removed and after<=before
        three_gain+=before-after;three_changes+=1;core_gain+=before-after;core_positive+=before>after
    # Restore membership changes after any earlier treelets. The fixed dialogue
    # shadow retains all the emitted questions and every other decision.
    for z in reversed(tags[b'QFCORE']):
        A,B,x,y,a,b,i=map(int,z.split())
        assert 0<=A<m and 0<=B<m and A!=B and y in shadow_groups[A] and x in shadow_groups[B]
        assert a in shadow_groups[A] or a==-1 and g[A]==1
        assert b in shadow_groups[B] and b!=x and g[B]>L
        assert a!=y and i<=qn and (not i or i>v['late'])
        def norm(u,v):return tuple(sorted((u,v)))
        O=[norm(a,x),norm(b,y)] if a>=0 else [norm(b,y)]
        C=[norm(a,y),norm(b,x)] if a>=0 else [norm(b,x)]
        for h,p,prev_v,new_v in [(A,a,x,y),(B,b,y,x)]:
            shadow_groups[h][shadow_groups[h].index(new_v)]=prev_v
            if p<0:assert not shadows[h];continue
            assert sum(new_v in e for e in shadows[h])==1
            assert norm(p,new_v) in shadows[h]
            shadows[h][shadows[h].index(norm(p,new_v))]=norm(p,prev_v)
        P=price(O)-price(C);assert P>=0
        # A paid query must have covered this exact candidate. Earlier replies
        # and public intervals are also allowed to supply one of the two cuts.
        if i:
            assert {x,y,b}|({a} if a>=0 else set())<=qs[i-1]
        core_gain+=P;core_positive+=P>0
    use=set();all_cut=0;shortcut=0;tree_gain=0;directed=0;directed_q=0;multi=0
    todo=[(int(z.split()[1]),0,z) for z in tags[b'QFTREE']]+[(int(z.split()[1]),1,z) for z in tags[b'QFDEL']]
    for _,kind,z in sorted(todo,reverse=True):
        h,i,k,*pairs=map(int,z.split());S=qs[i-1]
        assert v['late']<i<=v['final'] and 0<=h<m and len(groups[h])>L
        assert len(S)==L and S<=set(shadow_groups[h]) and not (S&use)
        use.update(S)
        if kind==0:
            P=[tuple(sorted(e)) for e in zip(pairs[::2],pairs[1::2],strict=True)]
            assert len(P)+1==len(S)
            assert {c for e in P for c in e}==S
            A=[(a,b) for a,b in shadows[h] if a in S and b in S]
            assert set(A)==set(reply(i)) and k==len(set(P)-set(A))
            g0=price(P)-price(A);assert g0>=0
            shadows[h]=[(a,b) for a,b in shadows[h] if a not in S or b not in S]+P
        else:
            steps=list(zip(pairs[::4],pairs[1::4],pairs[2::4],pairs[3::4],strict=True));assert len(steps)==k
            before=[tuple(sorted((a,b))) for a,b,x,y in steps]
            after=[tuple(sorted((x,y))) for a,b,x,y in steps]
            for e,f in reversed(list(zip(before,after,strict=True))):
                assert f in shadows[h] and e not in shadows[h] and path_has(reply(i),e,f)
                assert (price([f]),*f)<(price([e]),*e)
                shadows[h][shadows[h].index(f)]=e
            g0=price(before)-price(after);assert g0>=0
            directed+=g0;directed_q+=1
        all_cut+=k;shortcut+=g0>0;tree_gain+=g0;multi+=k>=2
    if tags[b'QFLOW']:
        assert all_cut==v['cut_count'] and v['final']-v['late']==v['tree_q']+v['core_q']
        if v['late']<v['final']:assert not any(qs[i] in qs[:i] for i in range(v['late'],len(qs)))
    shadow=out
    if todo or tags[b'QFCORE'] or tags[b'QFREPART'] or tags[b'QFTHREE']:
        z=split[:qn+1]
        for S,T in zip(shadow_groups,shadows,strict=True):
            z.append(b' '.join(str(v).encode() for v in S))
            z.extend(f'{a} {b}'.encode() for a,b in T)
        shadow=b'\n'.join(z)+b'\n'
        assert score(data,shadow)['score']==da['score']+tree_gain+core_gain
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
    early_hash=hashlib.sha256(b'\n'.join(split[:early_info[0]])).hexdigest()
    h0=hashlib.sha256(str(pre).encode()).hexdigest()
    rc=dict(**da,**late_verified);rc['subset_small']=len(final_cert)
    rc.update(v)
    rc.update(cover=cover,scope=int(cover>=400),samples=early_info[1],active=early_info[2],ineq=early_info[3],early_us=early_info[4],initial=init,init_small=it_small,final_mst=final,big_regret=big_regret,
          initial_hash=h0,early_hash=early_hash,tree_gain=tree_gain,tree_positive=shortcut,near_gain=near_s,near_positive=heavy,
          shadow_score=da['score']+tree_gain+core_gain,core_gain=core_gain,repart_gain=forced,three_gain=three_gain,three_changes=three_changes,core_positive=core_positive,multi_windows=multi,disconnected_gain=directed,disconnected_q=directed_q,shadow_hash=hashlib.sha256(shadow).hexdigest(),
          solver_cpu=float(tags[b'D2_SOLVER_CPU'][0].decode()),output_sha=hashlib.sha256(out).hexdigest(),
          diag='; '.join(r.decode() for r in err.splitlines() if not r.startswith((b'IQINIT ',b'QFTREE ',b'QFPAIR ',b'QFPACK ',b'QFDEL ',b'QFCORE ',b'QFREPART ',b'QFTHREE '))))
    return rc,shadow
