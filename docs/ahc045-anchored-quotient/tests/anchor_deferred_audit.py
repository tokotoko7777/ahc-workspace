"""Audit postponed original questions and protected exact patch repairs separately."""
from anchor_audit import audit as base_audit
from hashlib import sha256
from math import isqrt
from independent import score
from verify_path_certificate import mst

def audit(data,out,err):
    r,member_shadow=base_audit(data,out,err)
    n,m,Q,L,W=map(int,data.splitlines()[0].split())
    sizes=list(map(int,data.splitlines()[1].split()))
    xy=[tuple(map(int,z.split())) for z in data.splitlines()[n+2:]]
    T=member_shadow.splitlines()
    q=T.index(b'!');j=q+1
    parts=[];trees=[]
    for h,s in enumerate(sizes):
        parts.append(list(map(int,T[j].split())))
        trees.append({tuple(sorted(map(int,z.split()))) for z in T[j+1:j+s]})
        j+=s
    assert j==len(T)
    dh=[];events=[];repair=[];fill=[]
    for z in err.splitlines():
        t,*args=z.split()
        if t==b'ANCHORDEBT':dh.append(tuple(map(int,args)))
        if t==b'ANCHORDEFER':events.append(tuple(map(int,args)))
        if t==b'ANCHORBACKMOVE':repair.append(tuple(map(int,args)))
        if t==b'ANCHORFILL':fill.append(tuple(map(int,args)))
    assert len(dh)==len(fill)<=1
    debt=active=other=fixes=gain=0;seen=set();revised=member_shadow
    if dh:
        prefix,debt=dh[0]
        reserved,active,other,fixes=fill[0]
        assert debt==reserved and prefix==r['adapt'] and 0<debt<=6
        assert active+other==len(events)==r['anchor_paid']<=debt and fixes==len(repair)<=other
        ids={i:(k,S) for i,k,j,*S in events}
        assert sorted(ids)==list(range(r['pre']+1,q+1))
        assert sum(k for k,S in ids.values())==active
        for i,k,j,*S in events:
            assert k in (0,1) and len(S)==j and S==sorted(set(S))
            assert S==list(map(int,T[i-1].split()[2:]))
        for i,h,s,*edges in repair:
            key,S=ids[i];S=set(S);assert key==0 and len(S)==s and S<=set(parts[h]) and sizes[h]>L
            assert not S&seen;seen|=S
            cut={tuple(sorted(e)) for e in zip(edges[::2],edges[1::2],strict=True)}
            now={tuple(sorted((a,b))) for a,b,d in mst(S,xy)}
            assert len(cut)==len(now)==s-1 and now=={e for e in trees[h] if set(e)<=S}
            assert all(set(e)<=S for e in cut)
            def w(E):return sum(isqrt((xy[u][0]-xy[v][0])**2+(xy[u][1]-xy[v][1])**2) for u,v in E)
            g0=w(cut)-w(now);assert g0>=0;gain+=g0
            trees[h]=(trees[h]-now)|cut
        if repair:
            rows=T[:q+1]
            for V,E in zip(parts,trees,strict=True):
                rows.append(' '.join(map(str,V)).encode())
                rows.extend(f'{a} {b}'.encode() for a,b in sorted(E))
            revised=b'\n'.join(rows)+b'\n'
            assert score(data,revised)['score']==r['anchor_shadow']+gain
    else:assert not events and not repair
    r.update(deferred_slots=debt,fill_mixed=active,fill_original=other,fill_exact_repair=fixes,fill_original_gain=gain,
             deferred_full_shadow=r['anchor_shadow']+gain,defer_shadow_hash=sha256(revised).hexdigest())
    return r,member_shadow,revised
