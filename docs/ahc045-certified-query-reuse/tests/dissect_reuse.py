#!/usr/bin/env python3
import argparse,csv,re,json,statistics
from collections import Counter,defaultdict
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('tables',nargs='+',type=Path)
p.add_argument('--active',default='reuse');p.add_argument('--shadow',default='reuse_shadow')
a=p.parse_args()
output={}
def paired(A,B,field):
    keys=set(A)&set(B)
    return {x for x in keys if A[x][field]==B[x][field]}
for f in a.tables:
    tab=defaultdict(dict)
    for x in csv.DictReader(f.open()):tab[x['arm']][x['seed']]=x
    A=tab[a.active];B=tab[a.shadow];old=tab['old']
    if not A:continue
    match=paired(A,B,"query_hash")
    c=Counter();stat=[]
    for k,x in A.items():
        y=re.search(r'D2REUSERS ([0-9 ]+)(?:;|$)',x['diag'])
        if y:
            z=list(map(int,y[1].split()))
            fields='tape overlap connected supersets offers selected ns'.split()
            c.update(dict(zip(fields,z,strict=True)));stat.append(z[-1]/1e6)
    saving=sum(int(r["reuse_gain"]) for r in A.values())
    Qeq=paired(A,B,'queries')
    same_exact=sum(int(A[z]['score'])+int(A[z]['reuse_gain'])==int(B[z]['score']) for z in match)
    s=Counter()
    for k in match:
        d=int(A[k]['score'])-int(B[k]['score'])
        s['n']+=1;s['delta']+=d;s['win']+=d<0;s['lose']+=d>0
    output[f.stem]=dict(n=len(A),local_same_tape_saving=saving,
      issue_new_questions=0,q_equal_shadow=len(Qeq),query_hash_equal_shadow=len(match),
      query_hash_equal_incumbent=len(paired(A,old,'query_hash')),
      same_tape_unchanged_parent_footprint=same_exact,
      verified_superset_actions=sum(int(r["reuse_superset"]) for r in A.values()),
      p_max_ms=max(stat,default=0),p_median_ms=statistics.median(stat) if stat else 0,
      fixed_prefix_paired=dict(s),records=dict(c))
print(json.dumps(output,ensure_ascii=False,indent=2))
