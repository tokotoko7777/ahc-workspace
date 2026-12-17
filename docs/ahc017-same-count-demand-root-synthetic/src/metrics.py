#!/usr/bin/env python3
"""Predeclared offline rejection gates. This tool never selects a training root."""
from collections import Counter,defaultdict
from fractions import Fraction
from itertools import combinations
from pathlib import Path
from pipeline import table
from stages import ARMS

def pack(records,n,D,layer):
    # records: same proposed alternatives at the same root-independent snapshot
    norm=Fraction(1000,n*(n-1)*D)
    ret={}
    interesting=Counter()
    for e in records:
        if not e['legal']:interesting['disconnected']+=1;continue
        t=e['truth']
        interesting['true_gain']+=t<0
        interesting['true_loss']+=t>0
        interesting['true_tie']+=t==0
    rows=[e for e in records if e['legal']]
    sig=[(a,b) for a,b in combinations(rows,2) if abs(a['truth']-b['truth'])*norm>=1]
    for arm in ARMS:
        err=sum(2*((a['truth']-b['truth'])*(a[arm]-b[arm])<0)+(a[arm]==b[arm]) for a,b in sig)
        false_accept=sum(e[arm]<0<e['truth'] for e in rows)
        false_reject=sum(e['truth']<0<=e[arm] for e in rows)
        abs_estimate=sum(abs(e[arm]-e['truth']) for e in rows)*norm
        eligible=sorted((e[arm],e['id'],e['truth']) for e in rows)
        _,i,take=min([(0,-1,0),*eligible])
        opt=min([0]+[x['truth'] for x in rows])
        ret[arm]=dict(rank_penalty=err,false_accept=false_accept,false_reject=false_reject,
            abs_estimate_sum=abs_estimate,choice=i,choice_truth=take*norm,
            regret=(take-opt)*norm,worst_choice_harm=max(0,take*norm),
            predicted_ties=sum(e[arm]==0 for e in rows))
    return dict(layer=layer,count=len(records),qualifying=len(sig),truth=interesting,arms=ret)

def load_dir(path):
    a=table(path/'predict.csv');b=table(path/'truth.csv')
    out=[]
    for p,q in zip(a,b,strict=True):
        assert all(p[x]==q[x] for x in ('id','layer','legal'))
        z={k:int(p[k]) for k in ('id','layer','legal')}
        if z['legal']:
            z.update({k:int(p[k]) for k in ARMS});z['truth']=int(q['truth'])
        out.append(z)
    return out

def evaluate(runs):
    groups=[]
    for name,role,n,D,path in runs:
        rows=load_dir(path);assert len(rows)==12
        for l in (0,1):
            core=[a for a in rows if a['layer']==l];assert len(core)==6
            groups.append(dict(case=name,role=role,**pack(core,n,D,l)))
    bad=[]
    for l in (0,1):
        if sum(a['qualifying'] for a in groups if a['layer']==l)<12:bad.append(f'informative_pairs_{l}')
    for k in ('true_gain','true_loss'):
        if sum(a['truth'][k] for a in groups)<8:bad.append(k+'_underpowered')
    def add(arm,k,gs=groups):return sum(v['arms'][arm][k] for v in gs)
    def harm(arm,gs):return max(v['arms'][arm]['worst_choice_harm'] for v in gs)
    table0={}
    for old in ('A','Arot','B'):
        o=add(old,'rank_penalty');n=add('C','rank_penalty')
        if not o or n*10>o*9:bad.append('rank_improvement_'+old)
        for l in (0,1):
            gs=[v for v in groups if v['layer']==l]
            for k in ('rank_penalty','false_accept','regret'):
                if add('C',k,gs)>add(old,k,gs):bad.append(f'{k}_{old}_{l}')
            if harm('C',gs)>harm(old,gs):bad.append(f'worse_choice_{old}_{l}')
        s=[x for x in groups if x['role']=='capacity']
        if s and add('C','regret',s)>add(old,'regret',s):bad.append(f'capacity_regret_{old}')
        per={}
        for a in groups:per[a['case']]=per.get(a['case'],0)+a['arms'][old]['rank_penalty']-a['arms']['C']['rank_penalty']
        table0[old]=dict(old_penalty=o,new_penalty=n,difference_without_largest_case_gain=sum(per.values())-max(per.values()))
    return dict(synthetic_qa_only=True,estimated_time_or_rank=False,evidence=groups,comparators=table0,failed_checks=bad,
      would_advance_if_natural=not bad)

def jsonable(z):
    if isinstance(z,Fraction):return str(z)
    if isinstance(z,dict):return {k:jsonable(v) for k,v in z.items()}
    if isinstance(z,list):return [jsonable(v) for v in z]
    return z
