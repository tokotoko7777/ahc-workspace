#!/usr/bin/env python3
from pathlib import Path
import argparse,csv,collections,hashlib,json,statistics,re
P=argparse.ArgumentParser()
P.add_argument('score',type=Path)
P.add_argument('--protocol',type=Path,default=Path('stage/EARLY_PROTOCOL.md'))
a=P.parse_args()
assert hashlib.sha256(a.protocol.read_bytes()).hexdigest()=='1003f6fe47dee09082c7727784e5601f2c6f66b547e5b9cf76d38e14388e576e'
rows=list(csv.DictReader(a.score.open(),delimiter='\t'));assert len(rows)==78
groups=collections.defaultdict(dict)
for x in rows:
 idx=x['cohort'],x['case']
 arm=x['arm'],int(x['rep'])
 assert arm not in groups[idx]
 groups[idx][arm]=x
 for j in ('cost','common','integer'):
  x[j]=int(x[j])
 assert x['cost']<=x['common']<=x['integer']
def layer(k):
 return 'natural' if k[0]=='early-natural' else ('short' if k[0].startswith('early-short') else 'high')
sizes=collections.Counter(layer(k) for k in groups)
assert sizes=={'natural':12,'short':3,'high':3}
for k,R in groups.items():
 assert len({a['seed'] for a in R.values()})==1
 want={('old',0),('late',0),('shadow',0),('early',0)}
 if layer(k)=='short':want|={('old',1),('early',1)}
 assert set(R)==want
checks={'all-own-common-safe':all(r['cost']<=r['common'] for r in rows),
        'no-dose-byte-identity':all(r['sha256']==r['common_sha']==r['integer_sha'] for r in rows if ' dose_ready 0 ' in r['comment']),
        'short-repeats-are-no-dose':all(' dose_ready 0 ' in r['comment'] for r in rows if layer((r['cohort'],r['case']))=='short'),
        'wall-cap-2.55':all(float(r['wall'])<=2.55 for r in rows)}
slices={}
def comp(x,y):
 d=[a-b for a,b in zip(x,y,strict=True)]
 return dict(score=sum(x),control=sum(y),diff=sum(d),pct=100*sum(d)/sum(y),
             W=sum(i<0 for i in d),T=sum(i==0 for i in d),L=sum(i>0 for i in d),
             largest_gain=min(0,min(d)),excluding_largest=sum(d)-min(0,min(d)),
             worst_pct=max(0,100*max(z/k for z,k in zip(d,y,strict=True))))
for l in ('all','natural','high','short'):
 R=[r for k,r in groups.items() if l=='all' or layer(k)==l]
 s={'count':len(R)}
 for arm in ('old','late','shadow','early'):
  g=[r[arm,0] for r in R]
  s[arm]={k:sum(float(t[k]) for t in g) for k in ('common','integer','ops','pours')}
  s[arm].update(score=sum(t['cost'] for t in g),maxwall=max(float(t['wall']) for t in g),
                meancpu=statistics.mean(float(t['cpu']) for t in g),
                median_dp_us=statistics.median(int(re.search(r' spent_us (\d+) ',t['comment'])[1]) for t in g),
                iteration_mean=statistics.mean(int(re.search(r' completed (\d+) ',t['comment'])[1]) for t in g))
 X=[r['early',0]['cost'] for r in R]
 pre=[r['early',0]['common'] for r in R]
 paired=comp(X,pre);s['vs-own-common']=paired
 if l=='all':
  checks['paired-at-least-.5pct']=200*(paired['control']-paired['score'])>=paired['control']
  checks['paired-at-least-4-wins']=paired['W']>=4
  checks['paired-minus-best']=paired['excluding_largest']<0
 for arm in ('old','late','shadow'):
  Y=[r[arm,0]['cost'] for r in R]
  first=comp(X,Y);s['first-vs-'+arm]=first
  if l=='all':
   checks['first-worst-vs-'+arm]=all(100*a<=103*b for a,b in zip(X,Y,strict=True))
  if arm=='old':
   def best_of(R,arm):
    return min(t['cost'] for k,t in R.items() if k[0]==arm)
   x=[best_of(r,'early') for r in R]
   y=[best_of(r,'old') for r in R]
   external=comp(x,y);s['with-predeclared-short-repeats-vs-old']=external
  else:external=first
  if arm in ('old','shadow') and l=='all':
   checks['old-or-shadow-.35pct-vs-'+arm]=2000*(external['control']-external['score'])>=7*external['control']
   checks['old-or-shadow-3wins-vs-'+arm]=external['W']>=3
   checks['old-or-shadow-minus-best-vs-'+arm]=external['excluding_largest']<0
  if arm in ('old','shadow') and l=='natural':
   checks['natural-not-worse-.2pct-vs-'+arm]=500*external['score']<=501*external['control']
  if arm=='late' and l=='all':
   checks['aggregate-not-worse-.15pct-vs-late']=2000*first['score']<=2003*first['control']
 slices[l]=s
short={}
for k,rr in groups.items():
 if layer(k)!='short':continue
 short['.'.join(k)]={'scores':{f'{arm}.r{rep}':r['cost'] for (arm,rep),r in rr.items()},
                    'hash_variants':len({r['sha256'] for r in rr.values()}),
                    'within_run_byte_equal':all(r['sha256']==r['common_sha']==r['integer_sha'] for r in rr.values())}
print(json.dumps(dict(gate=all(checks.values()),checks=checks,slices=slices,short_negative_controls=short),indent=2))
