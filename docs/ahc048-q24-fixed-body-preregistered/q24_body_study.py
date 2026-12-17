#!/usr/bin/env python3
"""AHC048 fixed-body q19/q24 substudy. Imports unmodified frozen q19 renderer."""
import argparse
from dataclasses import dataclass
import hashlib
import itertools
import json
import math
from pathlib import Path

import reusable_wells48 as oracle
from matched_pool48 import Req, plan, predicted, min_pool_for_budget, geometry_one
from study_pool_q19 import read_case, render, integer_paints

def sha(b):return hashlib.sha256(b).hexdigest()

@dataclass(frozen=True)
class Case:
    n:int
    k:int
    h:int
    T:int
    D:int
    colors:tuple
    targets:tuple
    original:tuple

def refine(req,colors,target):
    if req.pure>=0:return req
    S=tuple(k for k,v in enumerate(req.mixed) if v)
    assert 2<=len(S)<=3 and sum(req.mixed)==19
    # Exact squared color error at denominator 24, on the same positive support.
    # Ascending tube order is inherited. Tie uses the lex tuple of weights.
    def quality(w):
        d=sum((sum(u*colors[k][i] for k,u in zip(S,w))-24*target[i])**2
              for i in range(3))
        return d,w
    candidates=((a,24-a) for a in range(1,24)) if len(S)==2 else (
        (a,b,24-a-b) for a in range(1,23) for b in range(1,24-a))
    xx=min(candidates,key=quality); out=[0]*len(colors)
    for c,u in zip(S,xx):out[c]=u
    assert all(out[i]>0 and req.mixed[i]>0 or out[i]==req.mixed[i]==0 for i in range(len(colors)))
    return Req(-1,tuple(out))

def new_tape(z):return [refine(a,z.colors,t) for a,t in zip(z.original,z.targets)]

def save_tape(q,z,seq):
    return f'{q} {z.k} {z.h} {z.T} {z.D}\n'+'\n'.join(
        f'P {x.pure}' if x.pure>=0 else 'M '+' '.join(map(str,x.mixed)) for x in seq)+'\n'

def score_terms(z,q,seq,s):
    weights=integer_paints(seq,q,z.k)
    rad=[sum((sum(z.colors[k][j]*w for k,w in enumerate(a))-q*t[j])**2 for j in range(3))
         for a,t in zip(weights,z.targets)]
    lo,hi=oracle.rounding_bounds(rad,q)
    E=math.fsum(math.sqrt(a)/(100000*q) for a in rad)
    v=s['V'];n=1+z.D*(v-z.h)
    a=oracle.rounding_bounds(rad,q,scale=10**9)
    assert a[0]>=lo and a[1]<=hi
    return dict(E=E,math_err_round=list(a),material_cost=z.D*(v-z.h),
                absolute_interval=[n+a[0],n+a[1]]), weights

def bodies(n):
    fullg,full=geometry_one(n,24)
    oldg,old=geometry_one(n,19)
    assert len(full)==15 and len(old)==20
    prefix=[x[:19] for x in full]
    keep=[v for row in prefix for v in row]
    tail=[v for row in full for v in row[19:]]
    assert len(set(keep))==15*19 and len(set(tail))==15*5
    assert not set(keep)&set(tail) and not set(tail)&set(fullg)
    assert all(a[0]==b[0] for a,b in zip(prefix,full))
    return (fullg,prefix),(fullg,full),(oldg,old)

def study(z,numbers24=None):
    assert z.n==20 and len(z.original)==len(z.targets)==z.h
    if z.T<=6000:return dict(guard_short=True,arms={}),{},{}
    all24=new_tape(z) if numbers24 is None else numbers24
    assert len(all24)==z.h
    for a,b in zip(z.original,all24):
        assert a.pure==b.pure
        if a.pure<0:
            assert tuple(i for i,k in enumerate(a.mixed) if k)==tuple(i for i,k in enumerate(b.mixed) if k)
    tapes={19:list(z.original),24:list(all24)}
    plans={q:plan(q,z.k,t) for q,t in tapes.items()}
    st0={q:score_terms(z,q,t,plans[q]) for q,t in tapes.items()}
    layouts=bodies(z.n)
    keys=('q19-prefix15','q24-full15','q19-native20')
    qs=(19,24,19)
    report={};outs={};geometries={}
    for mode,q,(g,pa) in zip(keys,qs,layouts):
        s=plans[q]
        need=min_pool_for_budget(z.h,s,z.T)
        P=s['peak'];F=s['full_lots'];R=s['rem_units']
        arm=dict(q=q,capacity=len(pa),body_spine=g[0][1],P=P,B_need=need,O_at_P=predicted(
            q,z.h,s,[None]*P)['O'],Dmin=s['Dmin'],V=s['V'],
            ending_q_units=R,full_lots=F,chunks=s['chunks'],**st0[q][0])
        report[mode]=arm
        if need is None:
            arm['status']='T-base';continue
        if P>len(pa):
            arm['status']='capacity';continue
        if need>len(pa):
            arm['status']='T-with-body';continue
        o=predicted(q,z.h,s,[None]*need)
        assert o['O']<=z.T
        arm.update(O=o['O'],plan_counts_ok=True)
        # This is already a physically legal q19 witness on the native board.
        # Avoid double-testing byte-identical work in the coverage-only table.
        if mode=='q19-native20' and 'q19-prefix15' in outs:
            arm.update(status='planned',uses_output_of='q19-prefix15',
                       output_sha=report['q19-prefix15']['output_sha'])
        else:
            tx,cmd,opening=render(z.n,q,tapes[q],s,[None]*need,g,pa)
            assert len(cmd)==o['O'] and sum(v[0]==1 for v in cmd)==s['V']
            assert sum(v[0]==2 for v in cmd)==z.h
            outs[mode]=tx;geometries[mode]=opening,cmd,st0[q][1]
            arm.update(status='planned',output_sha=sha(tx.encode()))
    return dict(guard_short=False,arms=report,
                tapes_sha={q:sha(save_tape(q,z,t).encode()) for q,t in tapes.items()}),outs,(tapes,geometries)


def nonnested_case():
    return Case(20,7,2,17000,115,((0,0,0),(19000,0,0),(0,10000,0),(0,0,10000),
         (30000,8000,0),(0,30000,6000),(8000,0,40000)),
         ((9000,0,0),(10000,0,0)),
         (Req.dose({0:10,1:9},7),Req.dose({0:9,1:10},7)))

def pressure_case(k):
    def mk(q):
        return [Req.dose({c:1,c+1:q-1},k) for c in range(0,k,2)]+[
            Req.dose({1:2,3:2,5:q-4},k)]
    a=mk(19);b=mk(24);h=len(a)
    return Case(20,k,h,17000,17,((0,0,0),)*k,((0,0,0),)*h,tuple(a)),b

def text_input(z):
    def tick(row):return ' '.join(f'{v//100000}.{v%100000:05d}' for v in row)
    return f'{z.n} {z.k} {z.h} {z.T} {z.D}\n'+'\n'.join(map(tick,[*z.colors,*z.targets]))+'\n'

def fixture_texts():
    files={}
    for name,k in [('nonnested',None),('capacity-k14',14),('capacity-k20',20)]:
        z,b=(nonnested_case(),None) if k is None else pressure_case(k)
        report,outputs,(t,gg)=study(z,b)
        files[f'{name}.in']=text_input(z)
        for q,seq in t.items():files[f'{name}.q{q}.tape']=save_tape(q,z,seq)
        for mode,x in outputs.items():
            files[f'{name}.{mode}.out']=x
            op,cmd,v=gg[mode]
            oracle.N=20;oracle.K=z.k
            j=oracle.ExactReplay(19 if mode.startswith('q19') else 24,op)
            for raw in cmd:j.apply(raw)
            assert j.delivered==v and j.v==report['arms'][mode]['V']
            assert sum(sum(x) for x in j.paint)==report['arms'][mode]['ending_q_units']
            assert not j.removed
        files[f'{name}.report.json']=json.dumps(report,indent=2)+'\n'
    return files

def exercise():
    # 0.19*9/19 is exact. 0.19*11/24 is not. Second complementary
    # target empties both batches so only the nonnested amount changes.
    z=nonnested_case()
    report,outputs,(t,gg)=study(z)
    assert t[24][0].mixed[:2]==(13,11) and t[24][1].mixed[:2]==(11,13)
    assert report['arms']['q19-prefix15']['absolute_interval']==[1,1]
    assert report['arms']['q24-full15']['absolute_interval']==[59,59]
    assert all(x['V']==2 and x['ending_q_units']==0 for x in report['arms'].values())
    g19,p19=bodies(20)[0];g24,p24=bodies(20)[1]
    assert g19==g24 and p19==[u[:19] for u in p24]
    mins={}
    for k,(open_,cmd,v) in gg.items():
        oracle.N=20;oracle.K=z.k
        r=oracle.ExactReplay(19 if k.startswith('q19') else 24,open_)
        for a in cmd:r.apply(a)
        assert r.delivered==v and r.v==2 and not r.removed
        mins[k]=len(cmd)
    # Tie follow-up: q=24 exact half of the same tube. Also force
    # a degenerate duplicate palette so the lex tiebreak remains visible.
    assert refine(Req.dose({0:10,1:9},7),z.colors,(9500,0,0)).mixed[:2]==(12,12)
    assert refine(Req.dose({0:10,1:9},7),((0,0,0),)*7,(0,0,0)).mixed[:2]==(1,23)
    round_cases=[([0,0],(0,0)),([120*120],(1,1)),([120*120-1],(0,0)),
                 ([61*61,61*61],(1,1))]
    for s,c in round_cases:assert oracle.rounding_bounds(s,24)==c
    failures={}
    for k in (14,20):
        z0,b=pressure_case(k)
        rr,oo,aux=study(z0,b)
        assert {u['P'] for u in rr['arms'].values()}=={k+3}
        assert rr['arms']['q19-prefix15']['status']==rr['arms']['q24-full15']['status']=='capacity'
        assert rr['arms']['q19-native20']['status']==('planned' if k==14 else 'capacity')
        failures[k]=rr
    return dict(nonnested=report,physical_checked_ops=mins,rounding_verified=len(round_cases),
                tie_checked=2,capacity_fixtures=failures),outputs,{19:save_tape(19,z,t[19]),24:save_tape(24,z,t[24])}

def alternate_main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--unit',action='store_true')
    p.add_argument('--emit-fixtures',type=Path)
    p.add_argument('--input',type=Path);p.add_argument('--q19',type=Path);p.add_argument('--out',type=Path)
    a=p.parse_args()
    if a.unit:
        d,_,_=exercise();print(json.dumps(d,indent=2));return
    if a.emit_fixtures:
        a.emit_fixtures.mkdir(exist_ok=False,parents=True)
        for name,x in fixture_texts().items():(a.emit_fixtures/name).write_text(x)
        return
    assert a.input and a.q19 and a.out
    raw=a.input.read_bytes();old=a.q19.read_bytes()
    n,k,h,T,D,q,seq,colors,targets=read_case(raw,old)
    assert q==19
    z=Case(n,k,h,T,D,tuple(colors),tuple(targets),tuple(seq))
    report,outputs,(tapes,_)=study(z)
    a.out.mkdir(parents=True,exist_ok=False)
    qt=save_tape(24,z,tapes[24])
    sha19=sha(save_tape(19,z,tapes[19]).encode())
    assert sha19==sha(old)
    (a.out/'q24.tape').write_text(qt)
    for nm,x in outputs.items():(a.out/(nm+'.out')).write_text(x)
    report.update(K=k,T=T,D=D,H=h,input_sha=sha(raw),q19_tape_sha=sha19,q24_tape_sha=sha(qt.encode()))
    print(json.dumps(report,indent=2))

if __name__=='__main__':alternate_main()
