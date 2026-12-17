#!/usr/bin/env python3
from pathlib import Path
import argparse,collections as C,csv,statistics as S,json,re,hashlib
p=argparse.ArgumentParser()
p.add_argument('score',type=Path)
p.add_argument('--protocol',type=Path,default=Path('stage/EARLY_INDEPENDENT_PROTOCOL.md'))
a=p.parse_args()
assert a.protocol.name=='EARLY_INDEPENDENT_PROTOCOL.md'
ARMS=('old','shadow','early')
g=C.defaultdict(dict);rows=list(csv.DictReader(a.score.open(),delimiter='\t'))
assert len(rows)==206
for r in rows:
 k=r['cohort'],r['case'];arm=r['arm'],int(r['rep'])
 assert arm not in g[k];g[k][arm]=r
 for f in ('cost','common','integer','pours','ops'):r[f]=int(r[f])
 for f in ('wall','cpu'):r[f]=float(r[f])
 for f,pat in [('complete',r' completed (\d+) '),('dose',r' dose_ready (\d+) '),('dp_us',r' spent_us (\d+) '),('pairs',r' pairs (\d+) ')]:
  r[f]=int(re.search(pat,r['comment'])[1])
want={'indep-early-natural':42,'indep-early-high12':4,'indep-early-high20':4,
      'indep-early-short4':4,'indep-early-short12':4}
assert C.Counter(k[0] for k in g)==want
for k,R in g.items():
 assert len({r['seed'] for r in R.values()})==1
 arms={(x,0) for x in ARMS}
 if 'short' in k[0]:
  arms|={(x,i) for x in ('old','early') for i in (1,2)}
  assert not any(r['dose'] for r in R.values())
 assert set(R)==arms
should_be_short=[r for r in rows if 'short' in r['cohort']]
checks={
 'same-run-safe':all(r['cost']<=r['common']<=r['integer'] for r in rows),
 'same-run-no-dose':all(r['sha256']==r['common_sha']==r['integer_sha'] and r['pairs']==r['dp_us']==0 for r in rows if not r['dose']),
 'same-run-shadow-and-old':all(r['sha256']==r['common_sha'] for r in rows if r['arm']!='early'),
 'wall-2.55':max(r['wall'] for r in rows)<=2.55}
def by(k):
 if 'natural' in k[0]:return 'natural'
 if 'high' in k[0]:return 'high'
 return 'short'
def cmp(x,y):
 d=[a-b for a,b in zip(x,y,strict=True)]
 return dict(score=sum(x),control=sum(y),delta=sum(d),pct=100*sum(d)/sum(y),
             W=sum(i<0 for i in d),T=sum(i==0 for i in d),L=sum(i>0 for i in d),
             largest_gain=-min(0,min(d)),delta_excluding_maximum_gain=sum(d)-min(0,min(d)),
             max_regression=max(0,max(d)),max_regression_pct=max(0,100*max(i/j for i,j in zip(d,y,strict=True))),
             worst_allowed=all(100*a<=103*b for a,b in zip(x,y,strict=True)))
stats={}
for layer in ('all','natural','high','short'):
 R=[r for k,r in g.items() if layer=='all' or by(k)==layer]
 e=[r['early',0]['cost'] for r in R]
 stat={'count':len(R)}
 for arm in ARMS:
  a0=[r[arm,0] for r in R]
  sel=stat[arm]={z:sum(v[z] for v in a0) for z in ('cost','common','integer','ops','pours')}
  sel.update(dose=sum(x['dose'] for x in a0),dp_us=max(x['dp_us'] for x in a0),
             maxwall=max(x['wall'] for x in a0),average_cpu=S.mean(x['cpu'] for x in a0),
             policies=S.mean(x['complete'] for x in a0))
 for control in ('own','old','shadow'):
  y=[r['early',0]['common'] if control=='own' else r[control,0]['cost'] for r in R]
  t=stat['against-'+control]=cmp(e,y)
  if layer=='all':
   checks[control+'-all-.5pct-and-10-win']=200*t['score']<=199*t['control'] and t['W']>=10
  if layer=='natural':
   checks[control+'-natural-.2pct-and-6-win']=500*t['score']<=499*t['control'] and t['W']>=6
  if layer in ('all','natural'):
   checks[control+'-'+layer+'-exclude-largest']=t['delta_excluding_maximum_gain']<0
  if control!='own':
   if layer=='all':checks[control+'-r0-worst-3-pct']=t['worst_allowed']
   if layer=='high':checks[control+'-high-nonworse-and-wins']=t['delta']<=0 and t['W']>=1
   if layer=='short':checks[control+'-short-r0-not-worse-.2pct']=500*t['score']<=501*t['control']
 if layer=='short':
  c=stat['short-median-old']=cmp([int(S.median(r['early',i]['cost'] for i in range(3))) for r in R],
                                [int(S.median(r['old',i]['cost'] for i in range(3))) for r in R])
  checks['short-medians-.2pct-and-worst3pct']=500*c['score']<=501*c['control'] and c['worst_allowed']
 stats[layer]=stat
worst={}
for control in ('own','old','shadow'):
 comparisons=[]
 for k,R in g.items():
  c=R['early',0];x=c['cost'];y=c['common'] if control=='own' else R[control,0]['cost']
  comparisons.append(dict(case='.'.join(k),seed=c['seed'],cost=x,baseline=y,delta=x-y,pct=100*(x-y)/y))
 worst[control]={'min':min(comparisons,key=lambda z:z['delta']),'max':max(comparisons,key=lambda z:z['pct'])}
sub=[]
for k,R in g.items():
 if by(k)!='short':continue
 sub.append(dict(case='.'.join(k),seed=R['old',0]['seed'],
                 variants=len({r['sha256'] for r in R.values()}),
                 details={f'{arm}.r{i}':{f:r[f] for f in ('cost','wall','cpu','complete','sha256')} for (arm,i),r in R.items()}))
print(json.dumps(dict(pass_gate=all(checks.values()),checks=checks,source_protocol_sha=hashlib.sha256(a.protocol.read_bytes()).hexdigest(),
                      separate_raw_short=sub,limits=dict(max_wall=max(r['wall'] for r in rows),max_cpu=max(r['cpu'] for r in rows)),
                      unique_replayed=sum(len({r[z] for r in R.values() for z in ('sha256','common_sha','integer_sha')}) for R in g.values()),
                      stats=stats,extremes=worst),indent=2))
