#!/usr/bin/env python3
"""Small read-only diagnostics on the eight fixed K15--20 q19 development tapes."""
import argparse, collections,json,math,statistics
from pathlib import Path
Q=19
LIMIT=20
H=1000
def coord(s):
    a,_,b=s.partition('.')
    assert len(b)<=5
    return int(a)*100000+int(b.ljust(5,'0'))
def sub(a,b):return tuple(x-y for x,y in zip(a,b))
def dot(a,b):return sum(x*y for x,y in zip(a,b))
def consumed(t):return [] if t[0]=='P' else t[1]
def token(s):
    a,*v=s.split()
    v=list(map(int,v))
    if a=='P':
        assert len(v)==1
        return a,v[0]
    assert a=='M'
    z=[(i,x) for i,x in enumerate(v) if x]
    assert 2<=len(z)<=3 and sum(x for i,x in z)==Q
    return a,z
def xerror(c,g,row):
    a,z=row
    if a=='P':return dot(u:=sub(c[z],g),u)*Q*Q
    v=[-Q*x for x in g]
    for i,x in z:
        for e in range(3):v[e]+=x*c[i][e]
    return dot(v,v)
def to_score(e):return math.sqrt(e)/(Q*10)
def marker(row):
    u,t=row
    return (1,((t,Q),)) if u=='P' else (len(t),tuple(t))
def trace(t,k,ground=None):
    r=[0]*k; v=[0]*k;fills=direct=chunks=wrap=0
    hist=collections.Counter();live_hist=collections.Counter();bad=[]
    for i,row in enumerate(t):
        on=sum(z>0 for z in r)
        h=[c for c,w in consumed(row) if w>r[c]]
        b=on+len(h);hist[b]+=1;live_hist[on]+=1
        if ground is not None:
            g=ground[i]
            assert (g['peak'],g['live'],g['new'],g['remaining_before'])==(b,on,h,r)
        if b>LIMIT:bad.append((i,b,r[:],on,len(h)))
        direct+=row[0]=='P';fills+=len(h)
        for c,w in consumed(row):
            cross=w>r[c]>0
            chunks+=1+cross;wrap+=cross;v[c]+=w
            r[c]+=Q*int(w>r[c])-w
            assert 0<=r[c]<Q
        if ground is not None:assert ground[i]['remaining_after']==r
    assert fills==sum((x+Q-1)//Q for x in v)
    assert sum(r)==Q*(fills+direct-H)
    F=sum(x//Q for x in v)
    def ops(B):return H+fills+direct+max(0,fills-B)+2*chunks-F
    P=max(hist)
    if ground is not None:assert len(ground)==len(t)
    return dict(P=P,over=len(bad),V=fills+direct,Vm=fills,direct=direct,chunk=chunks,wrap=wrap,
                remaining=sum(r),O_P=ops(P),O_20=ops(20),cols_used=sum(x>0 for x in v),
                p_hist=dict(sorted(hist.items())),L_hist=dict(sorted(live_hist.items())),
                faults=bad,rem_by_color=r)
def fixed_drains(row,r, L,colors,g,best):
    z=consumed(row);S=[c for c,v in z];m=len(S);scores=[];rank=math.inf
    budget=LIMIT-L
    # Every candidate keeps original nonzero support; reallocation of candidate mass is exact.
    feas=0
    for a in range(1,Q):
        if m==2:opts=((a,Q-a),)
        else:opts=((a,b,Q-a-b) for b in range(1,Q-a))
        for weight in opts:
            if sum(v>r[c] for c,v in zip(S,weight))>budget:continue
            z1=list(zip(S,weight));e=xerror(colors,g,('M',z1));feas+=1
            assert e>=best
            if e<rank:rank=e
    # A single direct drain (some existing positive tube exactly uses its remainder).
    one=math.inf;seen=set()
    for x,(c,a) in enumerate(z):
        if not r[c] or r[c]==a:continue
        d=r[c]-a
        for y,(j,v) in enumerate(z):
            if y==x or v-d<=0:continue
            a0=tuple((i,r[c] if i==c else v-d if i==j else u) for i,u in z)
            if a0 in seen:continue
            seen.add(a0)
            if sum(w>r[i] for i,w in a0)>budget:continue
            e=xerror(colors,g,('M',a0));assert e>=best
            one=min(one,e)
    return (None if min(rank,math.inf)==math.inf else to_score(rank)-to_score(best),
            None if one==math.inf else to_score(one)-to_score(best),feas)
def palette(t,k,colors,goals,base):
    count=[0]*k;mass=[0]*k
    for x in t:
        for c,w in consumed(x):count[c]+=1;mass[c]+=w
    blacklist=set(sorted(range(k),key=lambda c:(count[c],mass[c],c))[:max(0,k-17)])
    out=[];extra=0.;changed=0;maxextra=0.;used_direct=0
    rescued=0;rescue_points=0.;base_pure_omitted=0;retagged_omitted=0
    for i,(row,g,sq0) in enumerate(zip(t,goals,base,strict=True)):
        z=consumed(row)
        if not any(c in blacklist for c,w in z):
            base_pure_omitted+=int(row[0]=='P' and row[1] in blacklist)
            out.append(row);continue
        changed+=1
        remain=dict((c,w) for c,w in z if c not in blacklist)
        delta=Q-sum(remain.values())
        cand=[('P',c) for c in range(k) if c not in blacklist]
        for c in range(k):
            if c in blacklist:continue
            u=remain.copy();u[c]=u.get(c,0)+delta
            cand.append(('M',sorted(u.items())) if len(u)>1 else ('P',c))
        tag=lambda a:(xerror(colors,g,a),marker(a))
        strict=min(cand,key=tag)
        chosen=min([strict]+[('P',c) for c in blacklist],key=tag)
        score=xerror(colors,g,chosen)
        saved=to_score(xerror(colors,g,strict))-to_score(score)
        assert saved>=0
        rescued+=saved>0;rescue_points+=saved
        retagged_omitted+=int(chosen[0]=='P' and chosen[1] in blacklist)
        assert score>=sq0
        gain=to_score(score)-to_score(sq0)
        extra+=gain;maxextra=max(maxextra,gain)
        out.append(chosen);used_direct+=chosen[0]=='P'
    state=trace(out,k)
    assert state['P']<=LIMIT and not state['faults'] and state['cols_used']<=17
    return dict(omitted=sorted(blacklist),omitted_use_hist=[(c,count[c],mass[c]) for c in sorted(blacklist)],
                altered_rows=changed,retagged_pure=used_direct,extra_error_points=extra,max_one_error=maxextra,
                original_pure_using_omitted=base_pure_omitted,pure_omitted_after_edit=retagged_omitted,
                all_k_pure_strict_rescues_vs_only_keep=rescued,all_k_pure_rescue_points=rescue_points,
                **{n:state[n] for n in ('P','V','O_P','O_20','remaining','cols_used')})
def inspect(p):
    plan=json.loads((p/'plan.json').read_text())
    lines=(p/'input.txt').read_text().splitlines()
    n,k,h,T,D=map(int,lines[0].split())
    assert (n,h)==(20,H) and 15<=k<=20
    xyz=[tuple(map(coord,s.split())) for s in lines[1:]]
    C,g=xyz[:k],xyz[k:]
    txt=(p/'tape.txt').read_text().splitlines()
    assert list(map(int,txt[0].split()))==[Q,k,h,T,D]
    tape=[token(z) for z in txt[1:]]
    assert len(tape)==H
    baseline=trace(tape,k,plan['steps'])
    assert all(baseline[a]==plan[q] for a,q in [('P','peak'),('V','V'),('O_P','O_at_P')])
    sq=[xerror(C,d,z) for z,d in zip(tape,g,strict=True)]
    E=sum(map(to_score,sq))
    raw0=1+D*(baseline['V']-H)+round(E)
    warm=[len(tape)]*k;nxt=[None]*len(tape)
    for t in range(len(tape)-1,-1,-1):
        for c,w in consumed(tape[t]):warm[c]=t
        nxt[t]=warm[:]
    hzs=(4,8,16,32,64)
    last=[-10000]*k;prev=[None]*len(tape)
    for t,row in enumerate(tape):
        prev[t]=last[:]
        for c,a in consumed(row):last[c]=t
    near={str(B):0 for B in (8,16,32,64)}
    near_with_drain={str(B):0 for B in (8,16,32,64)}
    cover={str(W):0 for W in hzs}
    lst={str(W):[] for W in hzs}
    static_cost=[];ones=[];live=collections.Counter();impossible_room=0
    for t,P,r,L,N in baseline['faults']:
        assert tape[t][0]=='M'
        live[L]+=1
        for W in hzs:
            k0=sum(r[c]>0 and nxt[t][c]>=t+W for c in range(k))
            lst[str(W)].append(k0)
            cover[str(W)]+=k0>=P-LIMIT
        # An idle colour cannot vanish automatically. Count only a structural earlier anchor, not a valid repair.
        for B in (8,16,32,64):
            anch=[(c,prev[t][c]) for c in range(k) if r[c]>0 and nxt[t][c]>=t+16 and t-prev[t][c]<=B]
            near[str(B)]+=len(anch)>=P-LIMIT
            a=[c for c,u in anch if plan['steps'][u]['remaining_before'][c]>0]
            near_with_drain[str(B)]+=len(a)>=P-LIMIT
        x,y,f= fixed_drains(tape[t],r,L,C,g[t],sq[t])
        if x is not None:static_cost.append(x)
        else:impossible_room+=1
        if y is not None:ones.append(y)
    def stats(v):
        return dict(n=len(v),median=statistics.median(v) if v else None,max=max(v,default=None),
                    sum=sum(v))
    P=palette(tape,k,C,g,sq)
    P.update(error_pct=(100*P['extra_error_points']/E if E else None),
             material_change=D*(P['V']-baseline['V']),
             score_proxy=1+D*(P['V']-H)+round(E+P['extra_error_points']))
    return dict(case=p.name,K=k,T=T,D=D,reference_error_points=E,reference_cost_proxy=raw0,
                **{x:y for x,y in baseline.items() if x!='faults'},
                over_by_live=dict(sorted(live.items())),cover_by_future_idle=cover,
                future_idle_stats={W:stats(v) for W,v in lst.items()},
                idle16_with_prior_use_lookback=near,idle16_with_nonzero_old_r_lookback=near_with_drain,
                independent_frozen_row_same_support=stats(static_cost),independent_frozen_row_one_drain=stats(ones),
                impossible_with_same_support=impossible_room,
                static17_one_absorb_upper=P)
def main():
    p=argparse.ArgumentParser()
    p.add_argument('data',type=Path)
    a=p.parse_args()
    z=[inspect(f) for f in sorted(a.data.glob('2?-*'))]
    assert len(z)==8
    report=dict(cases=z,over_examples=sum(r['over'] for r in z),no_case_generation=True,
                no_render=True,no_scoring=True,no_adoption=True,
                old_tape_used_for_development_only=True)
    print(json.dumps(report,indent=2,ensure_ascii=False))
if __name__=='__main__':main()
