#!/usr/bin/env python3
"""Predetermined gates; no source edits or authentic data access."""
import argparse,csv,hashlib,json,math,statistics
from pathlib import Path
p=argparse.ArgumentParser()
for k in ('dir','freeze','out'):p.add_argument(k,type=Path)
a=p.parse_args()
scope=json.loads(a.freeze.read_text())['scope']
def is_target(row):
    n,d,q=(int(row[k]) for k in ('N','D','Q'))
    return q<10*n and (
        scope=='all-low-mid' or scope=='mid-D2-D7' and q>=3*n and d<=7 or
        scope=='low-mid-D2-D7' and d<=7 or scope=='mid-D3-D7' and q>=3*n and 3<=d<=7
    )
expected={'balanced-held':120,'natural-held':150,'stress':60,'timing':72,'high-guard':36}
out={}; pooled={}; failures=[]
def describe(z):
    d=[x-y for x,y in z];r=[x/y for x,y in z];log=[math.log(t) for t in r]
    return dict(cases=len(z),absolute=[sum(x for x,_ in z),sum(y for _,y in z)],
                win_tie_loss=[sum(x<0 for x in d),sum(x==0 for x in d),sum(x>0 for x in d)],
                raw_change=sum(d),worst_delta=max(d,default=0),
                without_best_win=sum(d)-min(0,min(d,default=0)),
                median_ratio=statistics.median(r) if r else None,
                geo_ratio=math.exp(statistics.mean(log)) if r else None,
                drop_best_geo=math.exp((sum(log)-min(0,min(log)))/(len(log)-1)) if len(log)>1 else None)
for phase,n in expected.items():
    by={}
    for r in csv.DictReader((a.dir/f'gate-{phase}.csv').open()):
        v=by.setdefault(r['arm'],{});assert r['file'] not in v;v[r['file']]=r
    I=set(by['old'])
    assert len(I)==n and all(set(x)==I for x in by.values())
    cand=by['candidate'];dt=[float(r['sec']) for r in cand.values()]
    D={};same=0
    for k,ref in by.items():
        if k=='candidate':continue
        assert all(cand[i]['input_sha256']==ref[i]['input_sha256'] for i in I)
        pair=[(int(cand[i]['score']),int(ref[i]['score'])) for i in I]
        target=[(int(cand[i]['score']),int(ref[i]['score'])) for i in I if is_target(cand[i])]
        D[k]=dict(all=describe(pair),target=describe(target),
                  total_wall=sum(float(r['sec']) for r in ref.values()))
        if phase in ('balanced-held','natural-held'):pooled.setdefault(k,[]).extend(target)
        if k=='old':
            same=sum(cand[i]['output_sha256']==ref[i]['output_sha256'] for i in I)
            for i in I:
                if not is_target(cand[i]) and cand[i]['output_sha256']!=ref[i]['output_sha256']:
                    failures.append([phase,i,'dialogue outside declared scope changed'])
    out[phase]=dict(n=n,same_as_old=same,seconds_median=statistics.median(dt),
        seconds_max=max(dt),compare=D)
    if max(dt)>=1.85:failures.append([phase,'time',max(dt)])
    if phase in ('balanced-held','natural-held','stress'):
        x,y=D['old']['all']['absolute']
        if x>y*(1.05 if phase=='stress' else 1.02):failures.append([phase,'raw_aggregate',x,y])
    # Paired official dialogues are compared bytewise even when the optional
    # second interactive implementation is disabled for wall-bound tapes.
    # The independent exact score/parser still executes for every run.
A={k:describe(x) for k,x in pooled.items()}
old=A['old'];w,_,l=old['win_tie_loss']
if not (w>=l and old['median_ratio']<=1 and old['geo_ratio']<1 and old['drop_best_geo']<1):
    failures.append(['paired target vs old',old])
for k,z in A.items():
    if k=='old':continue
    if z['geo_ratio']>=1 or z['drop_best_geo']>=1:failures.append(['paired target vs control',k,z])
out.update(scope=scope,pooled=A,failures=failures,decision='PASS' if not failures else 'FAIL')
a.out.write_text(json.dumps(out,indent=2)+'\n')
print(json.dumps({k:out[k] for k in ('scope','pooled','failures','decision')},indent=2))
raise SystemExit(bool(failures))
