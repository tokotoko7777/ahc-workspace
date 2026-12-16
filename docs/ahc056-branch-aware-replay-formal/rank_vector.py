#!/usr/bin/env python3
"""Independent vectorized common-baseline check, no reuse of rank.py."""
import csv, glob, json, sys, math
from pathlib import Path
import numpy as np
root,audit=map(Path,sys.argv[1:])
rows=[]
for f in sorted(audit.glob('cases-*.csv')):rows.extend(csv.DictReader(f.open()))
assert len(rows)==2000
with (root/'official/official-scores.csv').open()as f:
    z=list(csv.reader(f))[1:]
names=[x[0]for x in z]
m=np.array([list(map(int,x[1:]))for x in z],dtype=np.int64)
assert m.shape==(1105,2000)
mask=m>0
base=np.min(np.where(mask,m,np.iinfo(np.int64).max),axis=0)
arrays={k:np.array([max(0,int(x[f'{k}_score']))if x[f'{k}_legal']=='1' and x[f'{k}_within_limit']=='1' else 0 for x in rows],dtype=np.int64)for k in ('old','new')}
arrays['archived_old']=np.array([int(x['historical_old_raw'])for x in rows],dtype=np.int64)
s=json.loads((audit/'summary.json').read_text())
board={x['user']:x for x in csv.DictReader((audit/'historical_reranked.csv').open())}
def points(a,b):
    good=a>0
    d=np.where(good,a,1)
    c=b*10**9
    v=np.floor_divide(c,d)+((np.remainder(c,d)<<1)>=d)
    return np.where(good,v,0).sum(axis=-1,dtype=np.int64)
for name in ['archive','old','new','archived_old']:
    b=base if name=='archive'else np.minimum(base,np.where(arrays[name]>0,arrays[name],base))
    frozen=[int(x[f'base_{name}'])for x in rows];assert np.array_equal(b,frozen)
    hist=points(m,b);assert all(g==int(board[n][name])for g,n in zip(hist,names,strict=True))
    scores={k:int(points(x,b))for k,x in arrays.items()}
    assert scores==s['basis'][name]['own_scores_referenced_without_joint_insertion'] and hist[names.index('saharan')]==s['basis'][name]['saharan_value']
    if name!='archive':
        val=scores[name]
        j=[1+int(np.count_nonzero(hist>val)),int(np.count_nonzero(hist==val))]
        assert j==s['basis'][name]['rank_of_single_variant']
    print(name,len(hist),len(arrays),int(np.count_nonzero(base!=b)),'independent integer standings agree')
