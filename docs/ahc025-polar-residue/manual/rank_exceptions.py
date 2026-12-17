"""Additional post-test audit. Run from this study root AFTER both original audits.
python3 manual/rank_exceptions.py path/to/official-public
Uses only the four numeric result files; no solutions are read.
"""
import argparse,csv,json,hashlib,bisect
from array import array
from collections import Counter
from pathlib import Path
from functools import lru_cache
pa=argparse.ArgumentParser()
pa.add_argument('official',type=Path)
a=pa.parse_args()
def js(f):return json.loads(Path(f).read_bytes())
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
f=js('formal/ranked/summary.json')
ref=js('formal/independent.json')
for key in ('ranks','scores'):
 assert sha(a.official/key)==f['public_hashes'][key]
raw_results=js(a.official/'ranks')
first=[x['UserScreenName']for x in raw_results if x['Place']==1]
assert first==[f['official_winner'][0]]
with (a.official/'scores').open()as src:
 r=csv.reader(src);mode,co,_=next(r);K=int(co);people=[];mat=[]
 assert mode=='rank_min'and K==10**8
 for name,*values in r:
  people.append(name);mat.append(array('i',map(int,values)))
winner=people.index(first[0])
N=len(people);assert N==1085
cases=[r for x in sorted(Path('formal/ranked').glob('cases-*.csv'))for r in csv.DictReader(x.open())]
assert len(cases)==5000
@lru_cache(None)
def price(n,b,e):
 whole,rem=divmod(K*(2*n-2*b-e),2*n)
 return whole+int(rem>=n),int(rem==n),int(rem>n),int(rem<n and rem>0),int(rem==0)
rounds=('half','up','down','exact')
def counter():
 return {'tie_rows':0,'tied_other_total':0,'maximum_tied_other':0,**dict.fromkeys(rounds,0)}
sets=['incumbent','candidate']
sides={s:{'winner':counter(),'own':counter(),'beats_old_winner':0,'ties_old_winner':0} for s in sets}
bad=Counter();badrow=0;zeros=0;top_ties=0;invalid_first=0;valid_min=10**10
def add(bucket,n,b,e,expected):
 v,*q=price(n,b,e)
 assert v==expected
 bucket['tie_rows']+=int(e>0);bucket['tied_other_total']+=e
 bucket['maximum_tied_other']=max(bucket['maximum_tied_other'],e)
 for k,w in zip(rounds,q):bucket[k]+=w
for rec,col in zip(cases,zip(*mat,strict=True),strict=True):
 v=sorted(t for t in col if t>=0)
 if len(v)<N:
  badrow+=1;bad.update(x for x in col if x<0)
 if v:valid_min=min(valid_min,v[0])
 top_ties+=len(v)>1 and v[0]==v[1];zeros+=v.count(0)
 def counts(a):b=bisect.bisect_left(v,a);return b,bisect.bisect_right(v,a)-b
 w=col[winner]
 if w<0:invalid_first+=1
 else:b,e=counts(w);assert price(N,b,e-1)[0]==int(rec['archived_points'])
 for key in sets:
  d=sides[key];x=int(rec[key+'_score']);assert x>=1
  k,c=counts(x);add(d['own'],N+1,k,c,int(rec[key+'_added']))
  if w<0:
   assert int(rec[key+'_winner_added'])==0
   continue
  d['beats_old_winner']+=int(x<w);d['ties_old_winner']+=int(x==w)
  add(d['winner'],N+1,b+int(x<w),e-1+int(x==w),int(rec[key+'_winner_added']))
for s in sides:
 t=f['arms'][s];d=sides[s]
 assert t['best_added']==[first[0],ref[s]['winner']]
 assert t['own_added']==ref[s]['own']and t['added_rank']==ref[s]['rank']
 d['best_historical_name']=t['best_added'][0]
 d['added_first']='self' if t['own_added']>ref[s]['winner'] else ('tie' if t['own_added']==ref[s]['winner']else first[0])
 assert sum(d['own'][k]for k in rounds)==5000
 assert sum(d['winner'][k]for k in rounds)==5000-invalid_first
audit=dict(matrix_cells=N*5000,negative_counts={str(k):v for k,v in sorted(bad.items())},
           negative_cases=badrow,zero_cells=zeros,minimum_nonnegative=valid_min,winner_invalid=invalid_first,
           tied_first_cases=top_ties,denominator_history=N,denominator_each_added=N+1,arms=sides,
           sources={k:f['public_hashes'][k]for k in ('ranks','scores')})
out=Path('manual/exceptions.json')
if out.exists():assert js(out)==audit
else:out.write_text(json.dumps(audit,indent=2)+'\n')
print(json.dumps(audit,ensure_ascii=False))
