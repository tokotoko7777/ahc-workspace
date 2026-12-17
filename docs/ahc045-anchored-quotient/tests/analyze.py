#!/usr/bin/env python3
"""Paired absolute-cost comparisons with explicit scope and in-group opportunity."""
from pathlib import Path
from collections import defaultdict
import argparse,csv,json
p=argparse.ArgumentParser()
p.add_argument('files',nargs='+',type=Path);p.add_argument('--base',default='incumbent')
a=p.parse_args()
def num(r,k):return int(r[k])
def sums(rows,*cols):return {k:sum(num(r,k) for r in rows) for k in cols}
def describe(rows):
    n=len(rows)
    if not n:return None
    return dict(n=n,cost=sum(int(r['score']) for r in rows),
        max_wall=max(float(r['wall']) for r in rows),at_400=sum(int(r['queries'])==400 for r in rows),
        eligible=sum(int(r['likely'])>0 for r in rows),hypothetical_case=sum(int(r['hypothetical_positive'])>0 for r in rows),
        patch_case=sum(int(r['anchor_strict'])>0 for r in rows),
        **sums(rows,'anchor_paid','anchor_passive','anchor_paid_apply','anchor_gain','anchor_members','anchor_core_core',
               'anchor_bulk','active_probes','active_choices','active_moved','queries','used_free','priced','likely',
               'present','logged','hypothetical_positive','hypothetical_passive','hypothetical_first8',
               'hypothetical_first16','hypothetical_available','hypothetical_bulk','three_gain'))
def pair(rows,old):
    n=len(rows)
    if not n:return None
    assert {r['seed'] for r in rows}=={r['seed'] for r in old}
    old={r['seed']:r for r in old}
    score=[(int(r['score'])-int(old[r['seed']]['score']),r['seed']) for r in rows]
    pivot=sum(int(r['score']) for r in old.values())
    gain=sum(d for d,i in score)
    w=min(score);l=max(score)
    eq=[r for r in rows if r['queries']==old[r['seed']]['queries']]
    return dict(n=n,old=pivot,delta=gain,pct=100*gain/pivot,win=sum(d<0 for d,i in score),
        tie=sum(d==0 for d,i in score),loss=sum(d>0 for d,i in score),
        without_largest=gain-w[0],max_abs_loss=l,
        worst_pct=max(100*d/int(old[i]['score']) for d,i in score),
        same_q_n=len(eq),same_q_delta=sum(int(r['score'])-int(old[r['seed']]['score']) for r in eq),
        same_tape_n=sum(r['query_hash']==old[r['seed']]['query_hash'] for r in rows),
        same_tape_delta=sum(int(r['score'])-int(old[r['seed']]['score']) for r in rows if r['query_hash']==old[r['seed']]['query_hash']))
cat=defaultdict(list)
for p in a.files:
    for r in csv.DictReader(p.open()):
        r['target']=p.stem
        cat[r['arm']].append(r)
assert all(len({r['seed'] for r in rows})==len(rows) for rows in cat.values())
out={}
for arm,rows in cat.items():
    data={}
    for key,scope in [('overall',lambda r:True),
                      ('natural',lambda r:'natural' in r['target']),
                      ('L3',lambda r:r['l']=='3'),('L4',lambda r:r['l']=='4'),
                      ('L5-6',lambda r:int(r['l'])in [5,6]),('L7-8',lambda r:int(r['l'])in [7,8]),
                      ('M1-19',lambda r:int(r['m'])<20),('M20-99',lambda r:20<=int(r['m'])<100),
                      ('M100+',lambda r:int(r['m'])>=100),
                      ('forced',lambda r:'natural' not in r['target'])]:
        q=[r for r in rows if scope(r)]
        if q:
            data[key]={'arms':describe(q)}
            if a.base in cat and arm!=a.base:
                ori=[r for r in cat[a.base] if scope(r)]
                use={r['seed'] for r in q}&{r['seed'] for r in ori}
                data[key]['pair']=pair([r for r in q if r['seed'] in use],[r for r in ori if r['seed'] in use])
    out[arm]=data
print(json.dumps(out,indent=2))
