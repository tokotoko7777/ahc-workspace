#!/usr/bin/env python3
"""AHC061 fixed short-horizon cut/hold diagnostic. Not a policy/adoption result."""
import argparse
import csv
import gzip
import hashlib
import json
import math
import random
import re
from pathlib import Path

from pin_cut61 import (adjacent, available, connected, make_state, owned,
                       profile, read_public, reference_sim, score, simulate, State)

ARM = ('archive', 'hold3', 'hold1')
LAYERS = ((2,1),(2,5),(4,1),(4,5),(8,1),(8,5))
EARLY, LATE = range(55,86), range(94,98)
CONTROLLER_PROFILES = 4
CONTROLLER_EPS = .30

def digest(data):
    return hashlib.sha256(data).hexdigest()

def official_order_graph(n):
    # Official Rust lib.rs::get_candidates: R, D, L, U; never sort vertex IDs.
    return tuple(tuple((y+dy)*n+(x+dx) for dy,dx in ((0,1),(1,0),(0,-1),(-1,0))
                       if 0<=y+dy<n and 0<=x+dx<n) for y in range(n) for x in range(n))

def ordered(G, S, p):
    seen={S.pos[p]}
    occ=set(S.pos)-{S.pos[p]}
    q=[S.pos[p]]
    for v in q:
        if S.owner[v]==p:
            for u in G[v]:
                if u not in seen:
                    seen.add(u)
                    q.append(u)
    return [x for x in q if x not in occ]

def nominal_growth(V,U,S,p,v):
    own,lev=S.owner[v],S.level[v]
    return V[v] if own<0 or own==p and lev<U or own!=p and lev==1 else 0

def scalar_quality(V,U,S,p,v,w):
    o,l=S.owner[v],S.level[v]
    if o<0:return V[v]*w[0]
    if o==p:return V[v]*w[1] if l<U else 0.
    return V[v]*w[2 if l==1 else 3]

def ai(S,V,U,p,w,pair,order):
    r1,r2=pair
    if r1>=w[4]:
        val=[scalar_quality(V,U,S,p,v,w) for v in order]
        top=max(val)
        tol=1e-9*max(abs(top),1.)
        order=[x for x,v in zip(order,val) if v>=top-tol]
    return order[min(int(r2*len(order)),len(order)-1)]

def estimate_policy(S,V,U,turn,orders,legal):
    # Lightweight common PUBLIC continuation, not the 205th solver. It never
    # receives judge weights/r1/r2. No archived future outputs are replayed.
    rng=random.Random(6100712+turn)
    w=(.65,.65,.65,.65,CONTROLLER_EPS)
    profiles=[tuple(ai(S,V,U,p,w,(rng.random(),rng.random()),orders[p])
                    for p in range(1,len(S.pos))) for _ in range(CONTROLLER_PROFILES)]
    def evaluate(v):
        vals=[score(V,simulate(S,U,(v,*r),legal))[0] for r in profiles]
        return sum(vals),-v
    return max(orders[0],key=evaluate)

def change_gate(S,g):
    # Public structural preview only: no future moves/strengthening/survival model.
    a,b,c=map(list,(S.owner,S.level,S.pos))
    a[g]=0;b[g]=1;c[0]=g
    return State(tuple(a),tuple(b),tuple(c))

def candidate_pool(A,V,U,S,only_leader):
    legal,roots=available(A,S,owned(S,len(S.pos)))
    sc=score(V,S)[3]
    leader=max(sc[1:])
    ans=[]
    for v in sorted(legal[0]):
        p=S.owner[v]
        if p<=0 or S.level[v]!=1 or (only_leader and sc[p]!=leader):
            continue
        if len(connected(A,roots[p]-{v},S.pos[p]))+1>=len(roots[p]):
            continue
        after=change_gate(S,v)
        isles=profile(A,V,after,p,v)
        if not any(r['pin']>=2 for r in isles):
            continue
        newlegal,_=available(A,after,owned(after,len(S.pos)))
        actions=sorted((nominal_growth(V,U,S,p,x),x) for x in legal[p]-newlegal[p]-{v}
                       if nominal_growth(V,U,S,p,x)>0)
        shortlist=sorted(actions,reverse=True)[:2]
        ans.append(dict(gate=v,rival=p,denied=shortlist,total=sum(y for y,x in shortlist),
                        denied_count=len(actions),remote=sum(r['valuation'] for r in isles)))
    return sorted(ans,key=lambda r:(-r['total'],-r['denied_count'],r['gate']))

def judge_vec(G,S,V,U,turn,weights,tape,orders):
    return tuple(ai(S,V,U,p,weights[p-1],tape[turn-1][p-1],orders[p])
                 for p in range(1,len(S.pos)))

def safe_bounds(V,S,nleft):
    # Worst-case score increments/decrements for ANY continuation of this arm.
    # Each player adds at most one layer; other M-1 players can remove <= M-1.
    ss=score(V,S)[3]
    mn,mx=min(V),max(V)
    lo=[max(mn,s-nleft*(len(S.pos)-1)*mx) for s in ss]
    hi=[s+nleft*mx for s in ss]
    return (lo[0],max(hi[1:])),(hi[0],max(lo[1:]))

def never_beats(V,X,Y,nleft):
    # Upper ratio for X <= lower ratio for Y means X cannot strictly beat Y.
    # Because official rounding is monotone, this is sufficient, not necessary.
    _,(a,b)=safe_bounds(V,X,nleft)
    (c,d),_=safe_bounds(V,Y,nleft)
    return a*d<=b*c

def equal_requests_step(A,G,S,U,V,turn,own,weights,tape):
    l,_=available(A,S,owned(S,len(S.pos)))
    oo=[ordered(G,S,p) for p in range(len(S.pos))]
    assert all(set(o)==r and len(o)==len(r) for o,r in zip(oo,l))
    rr=(own,*judge_vec(G,S,V,U,turn,weights,tape,oo))
    post=simulate(S,U,rr,l)
    assert post==reference_sim(S,U,rr)
    return rr,post

def trial(A,G,V,U,pre,t,nsteps,last,root_move,gate,rival,weights,tape,details=False):
    assert t+nsteps-1<=last
    res={};states={}
    for arm in ARM:
        now=pre; rows=[]; history=[]
        cap=False; islands=set()
        for d in range(nsteps):
            tt=t+d
            l,roots=available(A,now,owned(now,len(now.pos)))
            oo=[ordered(G,now,p) for p in range(len(now.pos))]
            assert all(set(o)==r and len(o)==len(r) for o,r in zip(oo,l))
            h=3 if arm=='hold3' else 1 if arm=='hold1' else 0
            force=d>0 and cap and d<=h
            if d==0:
                self=root_move if arm=='archive' else gate
            elif force:
                assert now.pos[0]==gate and now.owner[gate]==0
                self=gate
            else:
                self=estimate_policy(now,V,U,tt,oo,l)
            # Self is decided before evaluation-only true judge tape is read.
            r=(self,*judge_vec(G,now,V,U,tt,weights,tape,oo))
            post=simulate(now,U,r,l)
            assert post==reference_sim(now,U,r)
            if d==0 and arm!='archive':
                cap=post.pos[0]==gate and post.owner[gate]==0
                if cap:
                    islands={i for z in profile(A,V,post,rival,gate) for i in z['cells']}
            enemy_connected=connected(A,owned(post,len(now.pos))[rival],post.pos[rival])
            parts=score(V,post)
            rows.append(dict(t=tt,score=parts[0],S0=parts[1],Q=parts[2],rival=parts[3][rival],
                      lead=[p for p,s in enumerate(parts[3][1:],1) if s==parts[2]],
                      gate_owner=post.owner[gate],gate_level=post.level[gate],
                      on_gate=post.pos[0]==gate,force=force,request=list(r),
                      island_still_owned=sum(post.owner[i]==rival for i in islands),
                      island_reached=len(islands & enemy_connected)))
            now=post;history.append(now)
        res[arm]=dict(capture=cap,island=sorted(islands),history=rows)
        states[arm]=history
    # H2 is root t and one post-root move. Both holds have identical histories.
    for d in range(min(2,nsteps)):
        assert states['hold3'][d]==states['hold1'][d]
        assert res['hold3']['history'][d]==res['hold1']['history'][d]
    base=res['archive']['history']
    marks=[k for k in (1,2,4,6,nsteps) if k<=nsteps]
    comparisons={}
    for k in sorted(set(marks)):
        b=base[k-1]
        days=last-(t+k-1)
        def cmp(a):
            x=res[a]['history'][k-1]
            den=x['S0']*b['Q']-b['S0']*x['Q']
            a0= b['Q']-x['Q']; own=x['S0']-b['S0']
            return dict(points=x['score']-b['score'],ratio_sign=(den>0)-(den<0),
                        ratio_cross=den,self_owned=own,denominator_reduction=a0,
                        rival_change=x['rival']-b['rival'],lead_changed=x['lead']!=b['lead'],
                        equal_state=states[a][k-1]==states['archive'][k-1],
                        provably_no_strict_gain_by_local_end=never_beats(V,states[a][k-1],
                                              states['archive'][k-1],nsteps-k),
                        days_until_game_end=days)
        comparisons[k]={a:cmp(a) for a in ARM[1:]}
    out=dict(comparisons=comparisons,active_hold={a:sum(z['force'] for z in x['history'])
             for a,x in res.items()},captured=res['hold1']['capture'],
             island_size=len(res['hold1']['island']))
    if details:out['arms']=res
    return out

def read_archived_public(root):
    src=root/'inputs/dev'
    cg={(r['file'],r['arm']):r for r in csv.DictReader((root/'runs/baseline/cases.csv').open())
        if r['rep']=='0' and r['arm']=='strong'}
    meta={(int(x['M']),int(x['U'])):x for x in csv.DictReader((src/'meta.csv').open())}
    plans=[]
    for M,U in LAYERS:
        r=meta[M,U]; f=r['file']; entry=cg[f,'strong']; pathname=src/'in'/f'{f}.txt'
        assert r['seed']==entry['seed']
        n,m,u,V,S,public_sha=read_public(pathname)
        A=adjacent(n);G=official_order_graph(n);assert (m,u)==(M,U)
        tape_path=root/'runs/baseline'/f'{f}-strong-0.log.gz'
        raw=tape_path.read_bytes()
        logged=[list(map(int,l.split())) for l in re.findall(rb'^Turn (.+)$',gzip.decompress(raw),re.M)]
        assert len(logged)==100 and digest(repr(logged).encode())==entry['moves']
        selected={}; audit={key:dict(any=0,leader=0,leader_positive=0) for key in ('early','late')}
        init=S
        for t,req in enumerate(logged,1):
            band='early' if t in EARLY else 'late' if t in LATE else None
            if band:
                any_gate=candidate_pool(A,V,U,S,False)
                eligible=[x for x in any_gate if score(V,S)[3][x['rival']]==score(V,S)[2]]
                pos=[x for x in eligible if x['total']>0]
                audit[band]['any']+=bool(any_gate);audit[band]['leader']+=bool(eligible)
                audit[band]['leader_positive']+=bool(pos)
                if band not in selected and pos:
                    sel=pos[0]
                    selected[band]=(t,S,sel,req[0])
            l,_=available(A,S,owned(S,m))
            P=simulate(S,U,req,l);assert P==reference_sim(S,U,req)
            S=P
        assert score(V,S)[0]==int(entry['score'])
        objective_rows=[dict(band=k,turn=t,gate=g,archive_root=x,state_hash=digest(repr(s).encode()))
                        for k,(t,s,g,x) in selected.items()]
        public_record=dict(file=f,seed=r['seed'],M=M,U=U,input_public_sha256=public_sha,
                           log_sha256=digest(raw),archived_official=int(entry['score']),
                           chosen=objective_rows,selection_counters=audit)
        plans.append((public_record,pathname,A,G,V,U,init,logged,selected))
    return plans

def full_judge_only(path,n,m,T):
    # Read true parameters and randomness only when a public plan already exists.
    text=path.read_bytes(); tokens=text.split()
    assert list(map(int,tokens[:3]))==[n,m,T]
    idx=4+n*n+2*m
    nums=[float(s) for s in tokens[idx:]]
    assert len(nums)==(5+2*T)*(m-1)
    b=5*(m-1)
    weights=[tuple(nums[5*i:5*i+5]) for i in range(m-1)]
    tail=nums[b:]
    tape=[tuple(tuple(tail[2*(t*(m-1)+p):2*(t*(m-1)+p)+2]) for p in range(m-1)) for t in range(T)]
    assert all(0<=x<1 for fr in tape for pair in fr for x in pair)
    return weights,tape

def fixed(root,run_branches):
    plans=read_archived_public(root)
    rows=[p[0] for p in plans]
    key=digest(json.dumps(rows,sort_keys=True,separators=(',',':')).encode())
    audit=[]
    if run_branches:
        for row,path,A,G,V,U,init,logged,plan in plans:
            weights,tape=full_judge_only(path,math.isqrt(len(A)),len(init.pos),100)
            S=init
            for t,req in enumerate(logged,1):
                rr,S=equal_requests_step(A,G,S,U,V,t,req[0],weights,tape)
                assert tuple(req)==rr,(row['file'],t,req,rr)
            assert score(V,S)[0]==row['archived_official']
            audit.append(dict(file=row['file'],validated_archived_vectors=len(logged)))
            for band,(t,S,g,x) in plan.items():
                h=6 if band=='early' else 101-t
                result=trial(A,G,V,U,S,t,h,100,x,g['gate'],g['rival'],weights,tape,True)
                audit.append(dict(file=row['file'],band=band,turn=t,horizon=h,projected=(band=='early'),
                                  root_match=x==g['gate'],**result))
    return dict(plan_sha256=key,public_selection=rows,judge_results=audit)

def synthetic():
    n=4;A=adjacent(n);G=official_order_graph(n);g=5;r=1;U=3
    V=(4,20,3,9,10,6,7,12,10,12,20,6,9,12,18,14)
    S=make_state(n,([1],[4,5,6,7],[9]),[1,4,9])
    a=available(A,S,owned(S,3))[0]
    after=simulate(S,U,(5,4,9),a)
    assert after==reference_sim(S,U,(5,4,9))
    assert G[5]==(6,9,4,1)
    assert ordered(G,S,1)==[4,5,8,0,6,7,10,2,11,3]
    assert ordered(G,after,1)==[4,8,0]
    w=((.5,.9,.6,.65,.25),(.65,.7,.9,.78,.30))
    rng=(.10,.12)
    assert ai(S,V,U,1,w[0],rng,ordered(G,S,1))==5
    assert ai(after,V,U,1,w[0],rng,ordered(G,after,1))==4
    # Fixed synthetic series: same capture root in all arms isolates duration from acquisition.
    examples=[]; counters=dict(samples=0,early_positive_terminal_negative=0,
                              winner_positive_terminal=0,failed_capture=0,desists=0)
    for seed in range(48):
        rng=random.Random(61124000+seed)
        rt=[tuple((rng.random(),rng.random()) for _ in range(2)) for _ in range(7)]
        a=trial(A,G,V,U,S,1,7,7,g,g,r,w,rt,True)
        counters['samples']+=1
        if not a['captured']:
            counters['failed_capture']+=1
            assert all(z['equal_state'] for b in a['comparisons'].values() for z in b.values())
        counters['desists']+=a['captured'] and not a['arms']['hold1']['history'][2]['on_gate']
        terminal=a['comparisons'][7]
        middle=a['comparisons'][4]
        pos=any(v['points']>0 for v in terminal.values())
        flip=[p for p in ARM[1:] if middle[p]['points']>0 and terminal[p]['points']<0]
        counters['winner_positive_terminal']+=pos
        counters['early_positive_terminal_negative']+=bool(flip)
        if flip and not examples:
            examples.append(dict(seed_suffix=seed,tape=rt,selected=flip,result=a,board=V,pre=dict(
                owner=S.owner,level=S.level,pos=S.pos)))
    return dict(**counters,example=examples,same_r_draw_changes_action=[5,4],weights=w,U=U)

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('root',type=Path,nargs='?');p.add_argument('--unit',action='store_true')
    p.add_argument('--judge',action='store_true')
    args=p.parse_args();assert args.unit or args.root
    result={}
    if args.unit:result['synthetic']=synthetic()
    if args.root:result['fixed']=fixed(args.root,args.judge)
    print(json.dumps(result,ensure_ascii=False,indent=2))
