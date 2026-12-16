#!/usr/bin/env python3
"""Independent exact integer rebase, verifying all published historical rank columns."""
import csv,json,sys
from pathlib import Path
import numpy as np
w,a=map(Path,sys.argv[1:])
rows=[x for p in sorted(a.glob('cases-*.csv'))for x in csv.DictReader(p.open())]
assert len(rows)==2000
raw=list(csv.reader((w/'official/official-scores.csv').open()))
names=[x[0] for x in raw[1:]]
m=np.array([[int(y)for y in x[1:]]for x in raw[1:]],dtype=np.int64)
assert m.shape==(1105,2000) and len(set(names))==1105
historic=np.min(np.where(m>0,m,np.iinfo(np.int64).max),axis=0)
old=np.array([int(x['old_score'])if x['old_legal']==x['old_within_limit']=='1' else 0 for x in rows])
new=np.array([int(x['new_score'])if x['new_legal']==x['new_within_limit']=='1' else 0 for x in rows])
prev=np.array([int(x['prior47_raw'])for x in rows])
v={'old':old,'new':new,'prior47':prev}
cf=lambda x:np.where(x>0,x,historic)
bases={'history':historic,'old_only':np.minimum(historic,cf(old)),'new_only':np.minimum(historic,cf(new)),
       'common':np.minimum(np.minimum(historic,cf(old)),cf(new)),'prior_only':np.minimum(historic,cf(prev)),
       'prior_new_common':np.minimum(np.minimum(historic,cf(prev)),cf(new))}
rep=json.loads((a/'summary.json').read_text())
hist={x['user']:x for x in csv.DictReader((a/'historical_reranked.csv').open())}
assert set(hist)==set(names)
stored={k:np.array([int(x['base_'+k])for x in rows])for k in bases}
def points(y,b,axis=-1):
 d=np.where(y>0,y,1)
 q,r=np.divmod(b*10**9,d)
 t=np.where(y>0,q+(r+r>=d),0)
 return t.sum(axis=axis,dtype=np.int64)if axis is not None else t
for k,b in bases.items():
 assert np.array_equal(stored[k],b)
 score=points(m,b)
 rr=rep['bases'][k]
 assert np.array_equal(score,[int(hist[u][k])for u in names])
 assert np.array_equal(np.array([rr['own'][z]for z in v]),np.array([points(y,b)for y in v.values()]))
 for z,y in v.items():
  n=points(y,b)
  assert rr['rank_if_one_added'][z]==[1+int(np.count_nonzero(score>n)),int(np.count_nonzero(score==n))]
 assert score[names.index('saharan')]==rr['official_original_winner']
 assert int(np.count_nonzero(b!=historic))==rr['changed']
 print(k,len(names),len(v),rr['changed'],'integer standings independently agree')
for z in ('old','new'):
 assert np.array_equal(points(v[z],bases['common'],axis=None),[int(x[z+'_relative_common'])for x in rows])
assert np.array_equal(points(m[names.index('saharan')],bases['common'],axis=None),[int(x['winner_relative_common'])for x in rows])
