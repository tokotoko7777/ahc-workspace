#!/usr/bin/env python3
"""Read-only independent q24 readback. No generation, official scoring or search."""
import argparse
import csv
from collections import Counter, defaultdict
from fractions import Fraction
import hashlib
import json
import math
from pathlib import Path
import re
import statistics

TITLES=('q19-prefix15','q24-full15','q19-native20')

def read(p):return json.loads(p.read_bytes())
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def dec(w):
    h,_,f=w.partition('.')
    assert h.isdigit() and (not f or f.isdigit()) and len(f)<=5
    return int(h)*10**5+int(f.ljust(5,'0'))

def arg_read(p):
    head,*x=p.read_text().splitlines()
    k=int(head.split()[1])
    q=[tuple(dec(u) for u in a.split()) for a in x]
    return q[:k],q[k:]

def tape(p,k):
    lines=p.read_text().splitlines();q,c,h,T,D=map(int,lines[0].split())
    assert c==k and len(lines)==h+1
    rec=[]
    for l in lines[1:]:
        tag,*v=l.split()
        if tag=='P':
            a,=map(int,v);assert 0<=a<k
            rec.append((tag,tuple(q if b==a else 0 for b in range(k))))
        else:
            d=tuple(map(int,v));assert tag=='M' and len(d)==k and sum(d)==q
            assert min(d)>=0 and 2<=sum(x>0 for x in d)<=3
            rec.append((tag,d))
    return q,h,T,D,rec

def dots(a,b):return sum(x*y for x,y in zip(a,b))
def sub(a,b):return tuple(x-y for x,y in zip(a,b))
def diff(C,t):
    C=tuple(C)
    return tuple(sum(w*c[i] for w,c in C)-t[i] for i in range(3))

def nearest_positive24_test(w,colors,goal):
    inds=[i for i,v in enumerate(w) if v]
    if len(inds)<2:return
    support=[colors[i] for i in inds]
    cand=[]
    def round_pair(z,u,lo,hi):
        D=dots(u,u)
        if D==0:return (lo,)
        x=-dots(z,u)//D
        return set(max(lo,min(hi,x+d)) for d in (0,1))
    last=support[-1]
    t=tuple(24*x for x in goal)
    if len(inds)==2:
        u=sub(support[0],last)
        v=sub(tuple(24*y for y in last),t)
        cand=[(a,24-a) for a in round_pair(v,u,1,23)]
    else:
        u=sub(support[1],last)
        for a in range(1,23):
            v=tuple(a*support[0][i]+(24-a)*last[i]-t[i] for i in range(3))
            cand.extend((a,b,24-a-b) for b in round_pair(v,u,1,23-a))
    def key(a):
        d=diff(zip(a,support),t)
        return dots(d,d),a
    assert min(cand,key=key)==tuple(w[i] for i in inds)

def physical(q,k,h,T,counts):
    # Independent interval proof: allocate conceptual numbered per-color lots
    # via cumulative units, and count overlaps of inclusive lifetimes.
    qty=[0]*k;lots={};C=0;direct=0
    for t,(tag,w) in enumerate(counts):
        if tag=='P':direct+=1;continue
        for x,want in enumerate(w):
            u=qty[x]
            if want:
                for b in range(u//q,(u+want-1)//q+1):
                    lo,_=lots.get((x,b),(t,t))
                    lots[x,b]=(lo,t)
                    C+=1
            qty[x]+=want
    Vm=len(lots);V=Vm+direct;F=sum(u//q for u in qty)
    rem=sum((-u)%q for u in qty)
    assert q*(V-h)==rem
    dd=[0]*(h+1);by=[[0]*(h+1) for _ in range(k)]
    for (x,b),(st,ed) in lots.items():
        if qty[x]<q*(b+1):ed=h-1
        dd[st]+=1;dd[ed+1]-=1
        by[x][st]+=1;by[x][ed+1]-=1
    def peak(diff_):
        best=n=0
        for a in diff_:
            n+=a;best=max(n,best)
        assert n==0
        return best
    P=peak(dd);Dmin=sum(map(peak,by))
    O0=h+V+2*C-F
    return dict(P=P,Dmin=Dmin,V=V,full_lots=F,chunks=C,ending_q_units=rem,
                O_at_P=O0+Vm-P,O0=O0,B_need=max(P,Vm-(T-O0)) if T>=O0 else None)

def half_up_cost(q,sq):
    # Round the sum using a certified interval, not one term at a time.
    mul=10**10;low=amb=0
    for n in sq:
        x=n*mul*mul
        y=math.isqrt(x)
        low+=y;amb+=int(y*y!=x)
    den=10*q*mul
    lo=(2*low+den)//(2*den)
    hi=lo if not amb else (2*(low+amb)+den-1)//(2*den)
    assert lo==hi,'unit receipt requires precise integer round'
    return lo

def one(root,row,outcomes):
    base=root/'measured'/row['id']
    data=read(base/'verified.json')
    assert all(data[name]==val for name,val in row.items())
    assert sha(base/'input.txt')==row['input_sha']
    colors,targets=arg_read(base/'input.txt')
    k=row['K'];assert len(colors)==k
    location={19:base/'q19.tape',24:base/'arms/q24.tape'}
    logs={}
    verified=0
    for q,file in location.items():
        qq,h,T,D,seq=tape(file,k)
        assert q==qq and h==1000 and len(targets)==h and (T,D)==(row['T'],row['D'])
        assert sha(file)==data['ledger'][f'q{q}_tape_sha']
        d=physical(q,k,h,T,seq)
        sq=[]
        for a,(_,weights) in zip(targets,seq):
            t=tuple(q*x for x in a)
            z=diff(zip(weights,colors),t)
            sq.append(dots(z,z))
        err=half_up_cost(q,sq)
        logs[q]=dict(seq=seq,phys=d,sq=sq,E_cost=err,mat=D*(d['V']-h),score=1+err+D*(d['V']-h))
    ups=downs=ties=0
    for t,((tag,a),(tag24,b),goal,ea,eb) in enumerate(zip(
            logs[19]['seq'],logs[24]['seq'],targets,logs[19]['sq'],logs[24]['sq'])):
        assert tag==tag24
        assert [j for j,w in enumerate(a) if w]==[j for j,w in enumerate(b) if w]
        # Every 250th target is verified against an analytic nearest integer.
        # This is not rerunning q24 or the candidate generator.
        if tag=='M' and t%250==0:nearest_positive24_test(b,colors,goal)
        sign=eb*19**2-ea*24**2
        ups+=sign>0;downs+=sign<0;ties+=sign==0
    assert ups+downs+ties==1000
    arm={}
    for name,cap,q in zip(TITLES,(15,15,20),(19,24,19)):
        p=logs[q]['phys']
        led=data['ledger']['arms'][name];rec=data['arms'][name]
        assert (led['capacity'],led['q'])==(cap,q)
        assert all(led[d]==p[d] for d in p if d!='O0')
        want=('T-base' if p['B_need'] is None else
              'capacity' if p['P']>cap else 'T-with-body' if p['B_need']>cap else 'official+integer')
        assert rec['status']==want
        if want=='official+integer':
            actual=rec.get('same_output_as',name)
            f=base/'arms'/f'{actual}.out'
            assert sha(f)==rec['output_sha']
            assert rec['O']==p['O0']+p['V']-(h-sum(tag=='M' for tag,_ in logs[q]['seq']))-p['B_need']
            ops=f.read_text().splitlines()[39:]
            assert len(ops)==rec['O'] and sum(z.startswith('1 ') for z in ops)==rec['V']
            assert sum(z.startswith('2 ') for z in ops)==h
            n=read(base/actual/'integer.stdout')
            official=(base/actual/'official.stdout').read_text()
            v=int(re.fullmatch(r'Score = (\d+)\s*',official)[1])
            assert n['V']==p['V'] and n['O']==rec['O'] and n['ending_q_units']==p['ending_q_units']
            assert v==rec['score']==logs[q]['score'] and rec['material_cost']==logs[q]['mat']
            if actual==name:
                verified+=1;outcomes.add(sha(f))
        arm[name]=dict(status=want,P=p['P'],B_need=p['B_need'],Dmin=p['Dmin'],V=p['V'],ending_q_units=p['ending_q_units'],
                       E_cost_math=logs[q]['E_cost'],material_cost=logs[q]['mat'],
                       hypothetical_abs=logs[q]['score'],O=rec.get('O'),score=rec.get('score'),
                       output_sha=rec.get('output_sha'),same_output_as=rec.get('same_output_as'))
    return dict(row,arms=arm,**{'q24_target_worse_count':ups,'q24_target_better_count':downs,
                               'q24_target_tied_count':ties,'distinct_output_certificates':verified})

def pair_out(rows,a):
    tab=Counter()
    comparisons=[]
    for p in rows:
        arm=p['arms']
        q=arm[a];b=arm['q24-full15']
        A=q['score'];B=b['score']
        if A is not None and B is not None:
            rat=Fraction(A-B,A)
            dy=b['E_cost_math']-q['E_cost_math'];dm=b['material_cost']-q['material_cost']
            assert B-A==dy+dm
            comparisons.append(dict(id=p['id'],a=A,b=B,total_delta=B-A,err_delta=dy,material_delta=dm,
                   ops_delta=b['O']-q['O'],improvement_fraction=[rat.numerator,rat.denominator]))
            tab['both']+=1
        else:
            tab['q19_only' if A is not None else 'q24_only' if B is not None else 'neither']+=1
    ratios=[Fraction(*x['improvement_fraction']) for x in comparisons]
    return dict(**{a:tab[a] for a in ('both','q19_only','q24_only','neither')},
        wins=sum(x>0 for x in ratios),ties=sum(x==0 for x in ratios),losses=sum(x<0 for x in ratios),
        ops_delta_range=[min(x['ops_delta'] for x in comparisons),max(x['ops_delta'] for x in comparisons)] if ratios else None,
        median=float(statistics.median(ratios)) if ratios else None,
        without_best=float(sum(ratios)-max(ratios)) if ratios else None,
        paired=comparisons)

def audit(root):
    f=root/'frozen';m=f/'manifest.json';p=read(m)
    msha=sha(m)
    assert (f/'manifest.sha256').read_text().split()[0]==msha
    assert sha(f/'excluded.txt')==p['exclude_sha']
    excluded=set(map(int,(f/'excluded.txt').read_text().split()))
    assert len(excluded)==p['exclude_count']
    selected=p['selection'];assert len(selected)==20;found=defaultdict(list)
    candidate=0;short=0
    for b in p['meta_batches']:
        batch=b['batch']
        path=f/f'meta{batch}.csv'
        assert sha(path)==b['meta_sha']
        ids=f/f'seeds{batch}.txt'
        assert sha(ids)==b['seeds_sha']
        xs=list(csv.DictReader(path.open()))
        ss=[int(i) for i in ids.read_text().split()]
        assert len(xs)==len(ss)==b['count'] and [int(r['seed']) for r in xs]==ss
        assert not set(ss)&excluded
        for r in xs:
            k,t,s=map(int,(r['K'],r['T'],r['seed']))
            candidate+=1;short+=t<=6000
            if not(6<=k<=20 and 14000<=t<=64000):continue
            kb=0 if k<=9 else 1 if k<=14 else 2;tb=t>=24000
            got=found[kb,int(tb)];n=4 if kb<2 else 2
            if len(got)<n:got.append(s)
    assert {k:[r['seed'] for r in selected if (r['K_band'],r['T_band'])==k] for k in found}==dict(found)
    verified=[];outputs=set()
    for r in selected:
        assert sha(f/r['input_rel'])==r['input_sha']
        if (root/'measured'/r['id']/'verified.json').is_file():verified.append(one(root,r,outputs))
    assert len(outputs)==sum(r['distinct_output_certificates'] for r in verified)
    old=read(root/'measured'/'summary.json')
    tables={}
    for band,dn in [('main',16),('side',4)]:
        rows=[x for x in verified if x['cohort']==band]
        shared=pair_out(rows,'q19-prefix15');native=pair_out(rows,'q19-native20')
        assert len(rows)==old[band]['processed'] and dn==old[band]['denominator']
        for a,b in [(shared,'same_body'),(native,'whole_board')]:
            assert all(a[x]==v for x,v in old[band][b].items())
        assert (shared['wins'],shared['ties'],shared['losses'])==tuple(old[band]['true_q24_'+x] for x in ('wins','ties','losses'))
        tables[band]=dict(n=dn,confirmed=len(rows),same=shared,whole=native,gate=old[band]['gate_open'],
            target_math={k:sum(x[f'q24_target_{k}_count'] for x in rows) for k in ('worse','better','tied')})
    return dict(manifest_sha=msha,meta_generated=candidate,short_meta_not_solved=short,exclusions=len(excluded),
                inspected=len(verified),distinct_physical_certificates=len(outputs),table=tables,rows=verified)

if __name__=='__main__':
    a=argparse.ArgumentParser(description=__doc__);a.add_argument('work',type=Path)
    print(json.dumps(audit(a.parse_args().work),indent=2,ensure_ascii=False))
