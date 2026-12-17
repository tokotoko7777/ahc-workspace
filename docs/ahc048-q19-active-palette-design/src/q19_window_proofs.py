#!/usr/bin/env python3
"""Tiny synthetic checks only: exact/modulo 2-color window DP and counterexamples."""
from collections import Counter
from dataclasses import dataclass
from itertools import product
import json,random
@dataclass(frozen=True)
class Mix:
    w: tuple[int,...]
@dataclass(frozen=True)
class Pure:
    c: int
def sim(Q,K,seq,r0=None):
    r=list(r0 or [0]*K);v=[0]*K;direct=[0]*K;P=[];C=F=0;states=[]
    for row in seq:
        states.append(tuple(r))
        if isinstance(row,Pure):
            direct[row.c]+=1
            P.append(sum(x>0 for x in r))
            continue
        a=row.w
        assert sum(a)==Q and 2<=sum(x>0 for x in a)<=3 and min(a)>=0
        new=[x>y for x,y in zip(a,r)]
        P.append(sum(x>0 for x in r)+sum(new))
        for i,(u,z) in enumerate(zip(a,r)):
            v[i]+=int(new[i]); C+=int(u>0)+int(u>z>0)
            F+=int(u>0 and (z-u)%Q==0)
        r=[(z-u)%Q for z,u in zip(r,a)]
    assert (sum(v)+sum(direct)-len(seq))*Q==sum(r)-sum(r0 or [0]*K)
    return dict(P=P,states=states,r=r,fill=v,direct=direct,V=sum(v)+sum(direct),chunks=C,full_depletions=F)
def wiggle(x,c,d,u):
    if isinstance(x,Pure):
        return x if u==0 else None
    z=list(x.w);z[c]+=u;z[d]-=u
    return Mix(tuple(z)) if min(z)>=0 and 2<=sum(q>0 for q in z)<=3 else None
def pigment(q,row,colors,desired):
    # Integer 1D norm: this is exact Euclidean color error in this toy.
    actual=q*colors[row.c] if isinstance(row,Pure) else sum(a*b for a,b in zip(row.w,colors))
    return abs(actual-q*desired)
def solve(Q,K,seq,r0,colors,targets,c,d,B,mod):
    t0=sim(Q,K,seq,r0)
    dptable={0:(0,0,())}
    for row,rb,y in zip(seq,t0['states'],targets):
        dp={}
        w_orig=(0,)*K if isinstance(row,Pure) else row.w
        prefix=sum(int(rb[j]>0)+int(w_orig[j]>rb[j]) for j in range(K) if j not in (c,d))
        for u,ans in dptable.items():
            s=(rb[c]-u)%Q
            t=(rb[d]+u)%Q
            for step in range(-w_orig[c],w_orig[d]+1):
                v=wiggle(row,c,d,step)
                if v is None:continue
                w=(0,)*K if isinstance(v,Pure) else v.w
                peak=prefix+int(s>0)+int(t>0)+int(w[c]>s)+int(w[d]>t)
                p=(u+step)%Q if mod else u+step
                r=(ans[0]+max(0,peak-B),ans[1]+pigment(Q,v,colors,y),ans[2]+(step,))
                if p not in dp or r<dp[p]:dp[p]=r
        dptable=dp
    return dptable[0]
def brute(Q,K,seq,r0,colors,targets,c,d,B,mod):
    actions=[]
    for x in seq:
        if isinstance(x,Pure):
            actions.append([(0,x)]);continue
        z=[]
        for j in range(-x.w[c],x.w[d]+1):
            v=wiggle(x,c,d,j)
            if v is not None:z.append((j,v))
        actions.append(z)
    ans=(1<<50,1<<50,())
    for z in product(*actions):
        ds,x=zip(*z)
        if (sum(ds)%Q if mod else sum(ds)):continue
        r=sim(Q,K,x,r0)
        score=(sum(max(0,p-B) for p in r['P']),sum(pigment(Q,v,colors,y) for v,y in zip(x,targets)),ds)
        ans=min(ans,score)
    return ans
def sample():
    rng=random.Random(1901917);checked=0;mods=0
    for i in range(54):
        Q=3+i%3;K=3;H=3+i%3
        cols=[rng.randrange(0,40) for _ in range(K)]
        desired=[rng.randrange(0,40) for _ in range(H)]
        r0=[rng.randrange(Q) for _ in range(K)]
        while sum(r0)%Q:r0[-1]=(r0[-1]+1)%Q
        seq=[]
        for j in range(H):
            if rng.randrange(4)==0:seq.append(Pure(rng.randrange(K)));continue
            w=[0]*K
            a,b=rng.sample(range(K),2);w[a]=w[b]=1
            for _ in range(Q-2):w[rng.randrange(K)]+=1
            seq.append(Mix(tuple(w)))
        c,d=rng.sample(range(K),2);B=rng.randrange(1,K+2)
        for mode in (False,True):
            got=solve(Q,K,seq,r0,cols,desired,c,d,B,mode)
            exact=brute(Q,K,seq,r0,cols,desired,c,d,B,mode)
            assert got==exact
            z=sim(Q,K,[wiggle(v,c,d,u) for v,u in zip(seq,got[2])],r0);ref=sim(Q,K,seq,r0)
            assert z['r']==ref['r'] and z['V']==ref['V']
            if not mode:assert z['fill']==ref['fill']
            mods+=bool(sum(got[2]))
            checked+=1
    return dict(checked=checked,mod_can_return_nonzero_exact=mods)
def toy_reasons():
    def pair(k,i,j,a,b):
        w=[0]*k;w[i]=a;w[j]=b;return Mix(tuple(w))
    high=[pair(20,2*i,2*i+1,1,18) for i in range(10)]
    high+=[pair(20,0,1,1,18),pair(20,0,1,17,2)]
    high+=[pair(20,2*i,2*i+1,18,1) for i in range(1,10)]
    a=sim(19,20,high)
    assert a['V']==len(high) and a['r']==[0]*20 and max(a['P'])==21
    tight=sim(19,3,[pair(3,0,1,1,18),pair(3,0,2,18,1)])
    assert tight['P']==[2,3] and sum(x>0 for x in tight['r'])==2
    pure=sim(19,2,[pair(2,0,1,1,18),Pure(0)])
    assert pure['r']==[18,1] and pure['P']==[2,2]
    u=sim(19,2,[pair(2,0,1,1,18),pair(2,0,1,1,18)])
    w=sim(19,2,[pair(2,0,1,10,9),pair(2,0,1,11,8)])
    assert u['r']==w['r']==[17,2] and u['V']==w['V']==3 and u['fill']!=w['fill']
    cols=[0,100000]
    g=52632
    e0=pigment(19,pair(2,0,1,9,10),cols,g)
    no=pigment(19,Pure(0),cols,g)
    yes=pigment(19,Pure(1),cols,g)
    assert e0==8 and (e0<yes<no)
    assert pigment(19,Pure(1),cols,100000)==0
    wants=[17]*18+[18]*2
    prefix=[]
    for i in range(sum(wants)//19):
        recipe=[0]*20
        left=19
        for c,v0 in enumerate(wants):
            units=min(v0,left)
            wants[c]-=units;left-=units;recipe[c]+=units
            if not left:break
        assert not left and 2<=sum(v>0 for v in recipe)<=3
        prefix.append(Mix(tuple(recipe)))
    trap=sim(19,20,prefix)
    assert trap['r']==[2]*18+[1,1] and max(trap['P'])==20
    top3=sum(sorted(trap['r'],reverse=True)[:3])
    assert top3==6<19 and sum(v>0 for v in trap['r'])==20
    p2=sim(19,20,prefix+[Pure(19)])
    assert p2['r']==trap['r'] and p2['P'][-1]==20
    return dict(filled_cage_only_pure=dict(prefix_P=max(trap['P']),r=trap['r'],next_max_old_top3=top3,pure_does_not_dry=True),
                terminal_multiple_still_P_gt20=dict(P=max(a['P']),V=a['V'],H=len(high),r=a['r']),
                after_not_peak=dict(peak=tight['P'][-1],after=sum(x>0 for x in tight['r'])),
                pure_direct_residue=pure['r'],
                mod_same_material_colors=dict(terminal_r=u['r'],V=u['V'],by_color_A=u['fill'],by_color_B=w['fill']),
                excluded_unique_pure=dict(near_exact_original=e0/190,allowed_only=no/190,all_pure=yes/190,pure_target_error=0))
if __name__=='__main__':print(json.dumps(dict(counterexamples=toy_reasons(),dp_comparison=sample()),indent=2))
