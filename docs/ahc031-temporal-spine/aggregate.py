#!/usr/bin/env python3
"""Paired cohort summaries. These normalized local summaries are not contest ranks."""
import csv,json,statistics
from pathlib import Path
here=Path(__file__).resolve().parent
S={}
def describe(r):
    return dict(total=sum(int(v['score']) for v in r),area=sum(int(v['area']) for v in r),
                h=sum(int(v['h']) for v in r),v=sum(int(v['v']) for v in r),
                wall_max=max(float(v['seconds']) for v in r),
                wall_median=statistics.median(float(v['seconds']) for v in r))
for kind in ('dev-mini','dev-vertical','dev-template','dev-column','pilot-spine','pilot-template',
             'pilot-column','pilot-anchor','held-a','held-b','stress','bare-check'):
    f=here/(kind+'.csv')
    if not f.exists():continue
    g={}
    for t in csv.DictReader(f.open()):
        a=g.setdefault(t["arm"],{});assert t["file"] not in a;a[t["file"]]=t
    ref=g.get('incumbent',g.get('base'))
    a={}
    for k,ts in g.items():
        ids=sorted(ts)
        if ref is not None:assert set(ref)==set(ids)
        v=dict(n=len(ids),**describe(list(ts.values())))
        if ref is not None:
            x=[int(ref[i]['score']) for i in ids];y=[int(ts[i]['score']) for i in ids]
            for i in ids:assert ref[i]['input_sha256']==ts[i]['input_sha256']
            ds=[j-i for i,j in zip(x,y,strict=True)]
            v.update(wtl=[sum(z<0 for z in ds),sum(z==0 for z in ds),sum(z>0 for z in ds)],
                frac_abs=(sum(y)-sum(x))/sum(x),median_ratio=statistics.median(j/i for i,j in zip(x,y)),
                worst=[dict(file=i,seed=ts[i]['seed'],D=int(ts[i]['D']),N=int(ts[i]['N']),
                            min_slack=int(ts[i]['min_slack']),old=int(ref[i]['score']),new=int(ts[i]['score']))
                       for i in sorted(ids,key=lambda i:int(ts[i]['score'])-int(ref[i]['score']),reverse=True)[:3]])
        for mark in ('TEMP','VERT','SPINE','TEMPLATE','COLUMN','ANCHOR'):
            rows=[[int(x) for x in v['metrics'].split(mark+' ')[1].split(' |')[0].split()] for v in ts.values()
                   if mark+' ' in v['metrics']]
            if rows:v[mark]=[sum(x) for x in zip(*rows,strict=True)]
        a[k]=v
    S[kind]=a
(here/'paired-summary.json').write_text(json.dumps(S,indent=2)+'\n')
