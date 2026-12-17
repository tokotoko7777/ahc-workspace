"""Independent AHC045 evaluator. Hidden coordinates are requested only here, after play."""
from collections import defaultdict,Counter
from hashlib import sha256
import math,re
from independent import score
from verify_path_certificate import mst
from flow_audit_v3 import audit as prior_audit

def audit(data, out, err):
    n,m,Q,L,W=map(int,data.splitlines()[0].split())
    sizes=list(map(int,data.splitlines()[1].split()))
    xy=[tuple(map(int,z.split())) for z in data.splitlines()[n+2:]]
    def ec(a,b):return (min(a,b),max(a,b))
    def price(edges):
        return sum(math.isqrt((xy[x][0]-xy[y][0])**2+(xy[x][1]-xy[y][1])**2) for x,y in edges)
    def mt(s):return [(x,y) for x,y,w in mst(s,xy)]
    def select(U,mask):
        assert 0<=mask<(1<<len(U))
        return {x for j,x in enumerate(U) if mask>>j&1}
    z=out.splitlines();f=z.index(b'!');i=f+1
    asks=[set(map(int,r.split()[2:])) for r in z[:f]]
    A=[];T=[]
    for s in sizes:
        U=sorted(map(int,z[i].split()));assert len(U)==s
        A.append(U);T.append({ec(*map(int,q.split())) for q in z[i+1:i+s]});i+=s
    assert len(asks)<=Q and i==len(z)
    latest=score(data,out)
    assert re.findall(rb'^Score = (\d+)$',err,re.M)==[str(latest['score']).encode()]
    orig_map={a:h for h,S in enumerate(A) for a in S}
    E=defaultdict(list)
    for row in err.splitlines():
        k,_,tail=row.partition(b' ')
        if k.startswith(b'ANCHOR'):E[k].append(tuple(map(int,tail.split())))
    M=E[b'ANCHORINFO']
    assert len(M)<=1
    U0=f if not M else M[0][0]
    r=dict(zip('pre used_free patches pair approximate priced likely logged present anchor_passive anchor_paid anchor_paid_apply anchor_us'.split(),
               M[0] if M else (f,Q-f,0,0,0,0,0,0,0,0,0,0,0),strict=True))
    assert r['used_free']==Q-U0 and f-U0==r['anchor_paid']
    assert len(E[b'ANCHORMOVE'])==r['anchor_paid_apply']+r['anchor_passive']
    assert r['anchor_paid']==len({tuple(sorted(q)) for q in asks[U0:]})
    assert not set(map(frozenset,asks[U0:]))&set(map(frozenset,asks[:U0]))
    read=set()
    moved=changed=core_pairs=bulk=lift=0
    for k,a,b,x,y,old,new,c0,c1,l,*rest in reversed(E[b'ANCHORMOVE']):
        S=rest[:l];old_e=rest[l:]
        assert len(set(S))==l and S==sorted(S) and len(old_e)==2*(l-2)
        assert 0<k<=f and set(S)<=asks[k-1] and not set(S)&read
        read.update(S)
        X=select(S,old);Y=set(S)-X
        B=select(S,new);C=set(S)-B
        assert 1<=len(X)==len(B) and 1<=len(Y)==len(C) and X!=B
        assert x<0 or x in X&B
        assert y<0 or y in Y&C
        assert (sizes[a]>L or sizes[b]>L) and a!=b
        if x<0:assert len(X)==sizes[a]
        else:assert sizes[a]>L
        if y<0:assert len(Y)==sizes[b]
        else:assert sizes[b]>L
        block={e for e in mt(asks[k-1]) if set(e)<=set(S)}
        assert len(block)==l-1 and block==set(mt(S))
        same=ec(c0,c1)
        assert same in block and (c0 in X)!=(c1 in X) and (c0 in B)!=(c1 in B)
        before={ec(u,v) for u,v in zip(old_e[::2],old_e[1::2],strict=True)}
        after=block-{same}
        assert len(before)==len(after)==l-2
        for h,old,new,anchor in [(a,X,B,x),(b,Y,C,y)]:
            assert new<=set(A[h])
            t={z for z in T[h] if set(z)<=new}
            assert t=={z for z in after if set(z)<=new} and len(t)==len(new)-1
            assert all(not(set(z)&(new-{anchor})) or set(z)<=new for z in T[h])
            e={z for z in before if set(z)<=old}
            assert len(e)==len(old)-1
            T[h]=(T[h]-t)|e
            A[h]=sorted((set(A[h])-new)|old)
            assert len(A[h])==sizes[h]
        gain=price(before)-price(after)
        assert gain>=0
        moved+=len(X^B)
        changed+=gain>0
        bulk+=max(len(X),len(Y))>=3
        core_pairs+=x>=0 and y>=0
        lift+=gain
    def rebuilt(u):
        out0=z[:u]+[b'!']
        for g,e in zip(A,T,strict=True):
            out0.append(' '.join(map(str,g)).encode())
            out0.extend(f'{a} {b}'.encode() for a,b in sorted(e))
        return b'\n'.join(out0)+b'\n'
    patch_shadow=rebuilt(f) if E[b'ANCHORMOVE'] else out
    full=score(data,patch_shadow)
    assert full['score']==latest['score']+lift
    old_transcript=rebuilt(U0) if E[b'ANCHORMOVE'] or U0!=f else out
    old_err=re.sub(rb'^Score = (\d+)$',b'Score = '+str(full['score']).encode(),err,flags=re.M)
    prior,prior_shadow=prior_audit(data,old_transcript,old_err)
    plan_log=E[b'ANCHORPLAN'];assert len(plan_log)<=1
    active=E[b'ANCHORACTIVE']
    assert not active or plan_log
    active_ids=[]
    for i,k,*cities in active:
        assert prior['small']<i<=prior['adapt'] and len(cities)==k and set(cities)==asks[i-1]
        assert len(cities)==len(set(cities)) and set(cities) not in asks[:i-1]
        active_ids.append(i)
    assert len(active_ids)==len(set(active_ids))
    obtained=sum(s[0] in active_ids for s in E[b'ANCHORMOVE'])
    actual_choices=Counter();pred_upper=[];passive_upper=[];extra=[]
    old_owner={a:h for h,S in enumerate(A) for a in S}
    for ask,a,b,x,y,old,npos,tested,expected,l,*S in E[b'ANCHORTRY']:
        assert tested>0 and npos*2>=tested and expected>0
        assert len(S)==l and 2<=l<=L and S==sorted(set(S))
        X=select(S,old);Y=set(S)-X
        assert all(old_owner[v]==a for v in X) and all(old_owner[v]==b for v in Y)
        for h,V,p0 in [(a,X,x),(b,Y,y)]:
            assert p0>=0 and p0 in V or V==set(A[h])
            assert len([e for e in T[h] if set(e)<=V])==len(V)-1
            assert all(not(set(e)&(V-{p0})) or set(e)<=V for e in T[h])
        ref=mt(S);adj=defaultdict(list)
        for u,v in ref:adj[u].append(v);adj[v].append(u)
        if ask>=0:
            assert set(S)<=asks[ask-1] and set(ref)=={e for e in mt(asks[ask-1]) if set(e)<=set(S)}
        old_score=price(e for h,V in [(a,X),(b,Y)] for e in T[h] if set(e)<=V)
        cand=[]
        for u,v in ref:
            if (u in X)==(v in X):continue
            visit={u};stack=[u];skip=ec(u,v)
            while stack:
                q=stack.pop()
                for r0 in adj[q]:
                    if ec(q,r0)!=skip and r0 not in visit:visit.add(r0);stack.append(r0)
            for got in (visit,set(S)-visit):
                if len(got)!=len(X) or got==X or (x>=0 and x not in got) or (y>=0 and y in got):continue
                benefit=old_score-price(e for e in ref if e!=skip)
                assert benefit>=0
                cand.append(benefit)
        actual_choices[l]+=any(cand)
        g0=max(cand,default=0)
        pred_upper.append((g0,set(S)))
        if ask>=0:passive_upper.append((g0,set(S)))
        if max(len(X),len(Y))>=3:extra.append(g0)
    def greedy_bound(entries,cap):
        # Ex post shrink, but use online logged order/overlap rules. Valid is
        # known ex post and never used in the actual solver's question policy.
        seen=set();v=0;used=0
        for gain,S in entries:
            if used==cap:break
            if S&seen:continue
            used+=1
            if gain>0:v+=gain;seen|=S
        return v
    assert len(pred_upper)==r['logged']
    prior.pop('diag')
    return dict(prior|latest|r,anchor_gain=lift,anchor_strict=changed,anchor_members=moved,
                anchor_core_core=core_pairs,anchor_bulk=bulk,active_probes=len(active_ids),
                active_choices=plan_log[0][-1] if plan_log else 0,active_moved=obtained,
                hypothetical_positive=sum(x>0 for x,S in pred_upper),
                hypothetical_passive=sum(x>0 for x,S in passive_upper),
                hypothetical_first8=greedy_bound(pred_upper,8),hypothetical_first16=greedy_bound(pred_upper,16),
                hypothetical_available=greedy_bound([z for z in pred_upper if z not in passive_upper],min(16,Q-f))+
                                       greedy_bound(passive_upper,40),
                hypothetical_bulk=sum(x>0 for x in extra),hypothetical_max=max((x for x,S in pred_upper),default=0),
                anchor_shadow=full['score'],anchor_tape_hash=sha256(b'\n'.join(z[:f])).hexdigest()),patch_shadow
