#!/usr/bin/env python3
"""AHC048 q16 short-lane certificate and renderer, separate from recorded solvers."""
import argparse
from fractions import Fraction
import hashlib
import json
from pathlib import Path

import reusable_wells48 as oracle
from matched_pool48 import Req, plan, predicted, min_pool_for_budget, geometry_one
from study_pool_q19 import parse_color, integer_paints, render

Q=16
N=20
CAP=23

def h256(b):return hashlib.sha256(b if isinstance(b,bytes) else b.encode()).hexdigest()

def exact_layout16():
    g=[(i,3) for i in range(N)]
    birds=[]
    for last in (0,6,12):
        a=[(last+i, j) for i in range(6)
             for j in ((2,1,0) if i%2==0 else (0,1,2))]
        birds.append(a[:Q])
    birds.extend([(i,j) for j in range(4,20)] for i in range(20))
    pts=[v for a in birds for v in a]
    assert len(birds)==CAP and len(set(pts))==len(pts)==Q*CAP
    assert not set(g)&set(pts) and len(g)+len(pts)==388
    assert all(oracle.edge(a,b) for row in birds for a,b in zip(row,row[1:]))
    ports=[oracle.edge(g[a[0][0]],a[0]) for a in birds]
    assert len(set(ports))==CAP
    # Same geometry family as previous one-spine code, but the pin is explicit.
    _,bound=geometry_one(N,Q)
    assert len(bound)==CAP
    return g,birds

def min_collector(B):
    assert B>0
    return max(1,(B-1)//2)  # ceil((B-2)/2)=floor((B-1)/2)

def geometric_report():
    rows={}
    for q in range(15,20):
        g,seq=geometry_one(N,q)
        lim=max(b for b in range(1,N*N+1) if q*b+min_collector(b)<=N*N)
        rows[q]=dict(one_spine_constructed=len(seq),best_found_spine=g[0][1],
                     general_single_collector_port_bound=lim)
    assert rows[16]['one_spine_constructed']==23
    assert [(j,rows[j]['general_single_collector_port_bound']) for j in (17,18,19)]==[
        (17,22),(18,21),(19,20)]
    assert 17*23+min_collector(23)==402
    return dict(table=rows,q16_area=388,q16_unused=12,
                q17_min_area_for_23=402,min_collector_to_feed_23=min_collector(23))

def absolute(z,q,tape,s):
    _,k,h,T,D,colors,goal=z
    w=integer_paints(tape,q,k);want=[]
    for a,t in zip(w,goal):
        sq=sum((sum(u*colors[i][j] for i,u in enumerate(a))-q*t[j])**2 for j in (0,1,2))
        want.append(sq)
    er=oracle.rounding_bounds(want,q,scale=10**10)
    v=s['V'];tax=D*(v-h)
    return dict(material_cost=tax,error_term_interval=er,
                mathematical_cost_interval=[1+tax+i for i in er]),w

def solve_tape(z,tape):
    n,k,h,T,D,_,_=z
    assert n==N and 1<=k<=20 and len(tape)==h
    if T<=6000:return {'status':'short-guard'},None,None,None
    p=plan(Q,k,tape)
    for r in tape:
        if r.pure<0:assert sum(w>0 for w in r.mixed)<=3
    P=p['peak'];charge=min_pool_for_budget(h,p,T)
    assert P<=min(k+3,23)
    if h==1000:assert predicted(Q,h,p,[None]*P)['O']<=10038
    report=dict(P=P,B_need=charge,V=p['V'],ending_q_units=p['rem_units'],
                Dmin=p['Dmin'],draw_chunks=p['chunks'],direct=p['direct'])
    e,w=absolute(z,Q,tape,p)
    report.update(e)
    if charge is None:report['status']='T-base';return report,None,None,None
    if charge>CAP:report['status']='T-with-body';return report,None,None,None
    g,paths=exact_layout16()
    text,op,opn=render(n,Q,tape,p,[None]*charge,g,paths)
    f=predicted(Q,h,p,[None]*charge)
    assert f['O']==len(op)<=T
    assert sum(v[0]==1 for v in op)==p['V']
    assert sum(v[0]==2 for v in op)==h
    assert sum(v[0]==4 for v in op)==f['O']-p['V']-h
    report.update(f,status='planned',out_sha256=h256(text))
    return report,text,(op,opn),w

def case_and_tape(inp,tape):
    n,k,h,T,D=map(int,inp.splitlines()[0].split())
    assert n==20 and 6<=k<=20 and h==1000 and 6000<T<=64000 and 10<=D<=10000
    r=[tuple(map(parse_color,x.split())) for x in inp.decode().splitlines()[1:]]
    assert len(r)==k+h and all(len(x)==3 for x in r)
    h0,*ls=tape.decode().splitlines()
    assert list(map(int,h0.split()))==[Q,k,h,T,D] and len(ls)==h
    ch=[]
    for s in ls:
        id,*bs=s.split()
        u=tuple(map(int,bs))
        if id=='P':
            assert len(u)==1 and 0<=u[0]<k
            ch.append(Req.raw(u[0]))
        else:
            assert id=='M' and len(u)==k and min(u)>=0 and sum(u)==Q
            assert 2<=sum(x>0 for x in u)<=3
            ch.append(Req(-1,u))
    return (n,k,h,T,D,tuple(r[:k]),tuple(r[k:])),ch

def pressure(q,K,pure_pool):
    return ([Req.dose({a:1,a+1:q-1},K) for a in range(0,K,2)] +
            ([Req.raw(c) for c in range(K)] if pure_pool else []) +
             [Req.dose({1:2,3:2,5:q-4},K)])

def cmys():
    return tuple((16*(25+i),16*(41+3*i%89),16*(10+7*i%91)) for i in range(20))

def pressure_case(pure):
    c=cmys()
    seq=pressure(Q,20,pure)
    g=[]
    for r in seq:
        if r.pure>=0:g.append(c[r.pure]);continue
        v=[sum(x*c[i][j] for i,x in enumerate(r.mixed)) for j in range(3)]
        assert all(y%Q==0 for y in v)
        g.append(tuple(y//Q for y in v))
    return (N,20,len(seq),14000,37,c,tuple(g)),seq

def inp_text(z):
    n,k,h,T,D,a,b=z
    def c(l):return ' '.join(f'{v//100000}.{v%100000:05d}' for v in l)
    return f'{n} {k} {h} {T} {D}\n'+'\n'.join(map(c,[*a,*b]))+'\n'

def tape_text(z,q,tape):
    n,k,h,T,D,*_=z
    return f'{q} {k} {h} {T} {D}\n'+'\n'.join(f'P {a.pure}' if a.pure>=0 else
             'M '+' '.join(map(str,a.mixed)) for a in tape)+'\n'

def verify(z,q,op,w):
    oracle.N=z[0];oracle.K=z[1]
    cmds,opening=op
    j=oracle.ExactReplay(q,opening)
    for a in cmds:j.apply(a)
    assert j.delivered==w and j.removed==0
    return j

def fixtures():
    report=geometric_report()
    arts={}
    good={}
    for name,flag in [('capacity23',False),('capacity23-direct-all20',True)]:
        z,t=pressure_case(flag)
        r,text,physical,w=solve_tape(z,t)
        j=verify(z,Q,physical,w)
        assert r['P']==23==r['B_need'] and r['V']==23+20*flag
        assert j.v==r['V'] and len(j.delivered)==z[2]
        assert r['mathematical_cost_interval']==[445,445] and r['ending_q_units']==Q*12
        good[name]=r
        arts[name+'.in']=inp_text(z)
        arts[name+'.tape']=tape_text(z,Q,t)
        arts[name+'.out']=text
    report['legal_pressure']=good

    # An eager detach is invalid, not a valid way to bypass the 23-slot peak.
    z=(20,20,1,14000,37,cmys(),(cmys()[0],));t=[Req.raw(0)]
    p=plan(Q,20,t);g,pa=exact_layout16()
    safe,cmd,opn=render(N,Q,t,p,[None]*CAP,g,pa)
    verify(z,Q,(cmd,opn),integer_paints(t,Q,20))
    receiver=g[0];a=pa[0][0]
    bad=[(1,*a,0),(4,*receiver,*a),(4,*receiver,*a),(2,*receiver)]
    try:
        verify(z,Q,(bad,opn),integer_paints(t,Q,20))
    except AssertionError as rc:
        assert 'non-integer split' in str(rc)
    else:raise AssertionError('eager valve closure must not pass')
    v=Fraction(len(g),len(g)+Q)
    assert v==Fraction(5,9) and v<Fraction(999999,1000000)
    walls=safe.splitlines()[:39]
    wrong='\n'.join([*walls,*(' '.join(map(str,s)) for s in bad)])+'\n'
    arts['eager-detach.in']=inp_text(z)
    arts['eager-detach-good.out']=safe
    arts['eager-detach-illegal.out']=wrong
    arts['eager-detach-good.tape']=tape_text(z,Q,t)
    report['illegal_counterexample']=dict(receiver_volume=[v.numerator,v.denominator],
                  official_expected='Cannot deliver (<1g)',shortage_is_legal_tolerance_hack=False,
                  q16_layout22_deficit=1)
    report['other_q_pressure']={}
    for q in (17,19):
        s=plan(q,20,pressure(q,20,False))
        assert s['peak']==23
        report['other_q_pressure'][q]=dict(P=s['peak'],supported=False,
                                           constructed=len(geometry_one(N,q)[1]))
    arts['fixtures.json']=json.dumps(report,indent=2)+'\n'
    return report,arts

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--unit',action='store_true')
    p.add_argument('--emit-fixtures',type=Path)
    p.add_argument('--input',type=Path);p.add_argument('--tape',type=Path);p.add_argument('--out',type=Path)
    a=p.parse_args()
    if a.unit or a.emit_fixtures:
        r,fs=fixtures()
        if a.emit_fixtures:
            a.emit_fixtures.mkdir(parents=True,exist_ok=False)
            for f,t in fs.items():(a.emit_fixtures/f).write_text(t)
        print(json.dumps(r,ensure_ascii=False,indent=2));return
    assert a.input and a.tape and a.out
    inp=a.input.read_bytes();t=a.tape.read_bytes()
    z,seq=case_and_tape(inp,t)
    rep,out,_,_=solve_tape(z,seq)
    rep.update(input_sha256=h256(inp),tape_sha256=h256(t))
    if out is not None:
        assert not a.out.exists()
        a.out.write_text(out)
    print(json.dumps(rep,ensure_ascii=False,indent=2))

if __name__=='__main__':main()
