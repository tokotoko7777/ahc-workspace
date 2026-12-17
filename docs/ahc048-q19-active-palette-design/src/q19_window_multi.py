#!/usr/bin/env python3
"""Small synthetic 1--3-color window DP proof: pruning/anchors/true 1D norm."""
from collections import Counter
from itertools import product
import json,random
from q19_window_proofs import Mix,Pure,sim,pigment
def compositions(q,k):
    if k==0:
        if q==0:yield ()
        return
    if k==1:
        yield (q,)
        return
    for i in range(q+1):
        for rest in compositions(q-i,k-1):yield (i,*rest)
def mark(row,q):
    if isinstance(row,Pure):return (1,((row.c,q),))
    z=tuple((i,x) for i,x in enumerate(row.w) if x)
    return len(z),z
def choices(row,picked,paused):
    if isinstance(row,Pure):
        yield (0,)*(len(picked)-1),row
        return
    for w in compositions(sum(row.w[c] for c in picked),len(picked)):
        a=list(row.w)
        for i,v in zip(picked,w,strict=True):a[i]=v
        if not 2<=sum(x>0 for x in a)<=3 or any(a[c]>0 for c in paused):continue
        yield tuple(a[c]-row.w[c] for c in picked[:-1]),Mix(tuple(a))
def idx(d,q,mod):
    return tuple(x%q for x in d) if mod else tuple(d)
def sumv(a,b,q,mod):return idx((x+y for x,y in zip(a,b,strict=True)),q,mod)
def inverse(a,q,mod):return idx((-x for x in a),q,mod)
def check_unpaused(Q,K,seq,r0,colors,goals,picked,anchors,capacity,hard,mod):
    raw=sim(Q,K,seq,r0)
    z=(0,)*(len(picked)-1)
    D=[list(choices(row,picked,pause)) for row,pause in zip(seq,anchors,strict=True)]
    back=[set() for _ in range(len(seq)+1)];back[-1]={z}
    for i in reversed(range(len(seq))):
        back[i]={sumv(d,b,Q,mod) for d,row in D[i] for b in back[i+1]}
    kept={z:(0,0,())};seen=Counter()
    for i,row in enumerate(seq):
        rb=raw['states'][i]
        new={}
        for d,a in kept.items():
            r=list(rb)
            for c,v in zip(picked,(*d,-sum(d)),strict=True):r[c]=(r[c]-v)%Q
            if any(r[c] for c in anchors[i]):seen['paused_before']+=1;continue
            for w,x in D[i]:
                du=sumv(d,w,Q,mod)
                if inverse(du,Q,mod) not in back[i+1]:seen['cannot_restore']+=1;continue
                P=sum(y>0 for y in r)+(0 if isinstance(x,Pure) else sum(v>y for v,y in zip(x.w,r,strict=True)))
                if P>capacity and hard:seen['capacity']+=1;continue
                s=(a[0]+max(0,P-capacity),a[1]+pigment(Q,x,colors,goals[i]),a[2]+(mark(x,Q),))
                if du not in new or s<new[du]:new[du]=s
                else:seen['dominated']+=1
        kept=new
    ans=kept.get(z)
    brute=None
    for v in product(*D):
        delta=tuple(sum(z) for z in zip(*(x[0] for x in v),strict=True))
        if idx(delta,Q,mod)!=(0,)*(len(picked)-1):continue
        t=[x[1] for x in v]
        r=sim(Q,K,t,r0)
        if hard and max(r['P'])>capacity:continue
        if any(any(rr[c]>0 for c in a) for rr,a in zip(r['states'],anchors,strict=True)):continue
        assert r['r']==raw['r'] and r['V']==raw['V']
        if not mod:assert r['fill']==raw['fill']
        O=(sum(max(0,p-capacity) for p in r['P']),sum(pigment(Q,x,colors,g)for x,g in zip(t,goals,strict=True)),tuple(mark(x,Q)for x in t))
        if brute is None or O<brute:brute=O
    assert ans==brute
    return ans,seen
def test():
    rng=random.Random(171916)
    stats=Counter();allseen=Counter()
    for i in range(30):
        Q=3+i%2;K=4;H=3+i%2
        seq=[]
        for _ in range(H):
            if rng.randrange(5)==0:seq.append(Pure(rng.randrange(K)));continue
            w=[0]*K
            draw=rng.sample(range(K),3)
            for j in draw[:2]:w[j]+=1
            for j in range(Q-2):w[rng.choice(draw)]+=1
            seq.append(Mix(tuple(w)))
        r0=[rng.randrange(Q) for _ in range(K)]
        r0[-1]=(-sum(r0[:-1]))%Q
        colors=[rng.randrange(50) for _ in range(K)];goals=[rng.randrange(50) for _ in range(H)]
        n=1+i%3;chosen=tuple(sorted(rng.sample(range(K),n)))
        anchors=[set() for _ in seq]
        if i%4==0:
            begin=rng.randrange(H);c=rng.choice(chosen)
            for t in range(begin,min(begin+2,H)):anchors[t].add(c)
        cap=2+i%3
        for mod in (True,False):
            for hard in (True,False):
                a,s=check_unpaused(Q,K,seq,r0,colors,goals,chosen,anchors,cap,hard,mod)
                allseen.update(s)
                stats['checked']+=1
                stats[f'checked_colors_{n}']+=1
                stats['attainable']+=a is not None
                stats['infeasible']+=a is None
    assert all(allseen[c]>0 for c in ('paused_before','cannot_restore','capacity','dominated'))
    print(json.dumps(dict(stats=stats,explicit_prunes=allseen),indent=2))
if __name__=='__main__':test()
