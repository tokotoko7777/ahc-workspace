#!/usr/bin/env python3
import argparse,collections as C,csv,json,statistics as S,re
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('tsv',type=Path);a=p.parse_args()
R=list(csv.DictReader(a.tsv.open(),delimiter='\t'));assert len(R)==168
G=C.defaultdict(dict)
for r in R:
 key=r['cohort'],r['case']
 index=r['arm'],int(r['rep'])
 assert index not in G[key]
 G[key][index]=r
 for k in ('cost','common','integer','ops','pours','K','T','D'):r[k]=int(r[k])
 for k in ('wall','cpu'):r[k]=float(r[k])
 z=next(x.split()[1:] for x in r['comment'].split(' | ') if x.startswith('RENDER048 '))
 tel={k:int(v) for k,v in zip(z[::2],z[1::2],strict=True)};r.update(tel)
 r['policies']=int(re.search(r' completed (\d+) ', r['comment'])[1])
 assert r['cost']<=r['common']<=r['integer'] and r['ops']<=r['T']
 assert r['legacy']==(r['legacy_sha']!='-') and r['moving']==(r['moving_sha']!='-')
 if r['legacy']:
  r['legacy_cost']=int(r['legacy_cost'])
  assert r['common']==min(r['legacy_cost'],r['integer'])
 if r['moving']:
  r['moving_cost']=int(r['moving_cost'])
  assert r['legacy_cost']-r['moving_cost']==r['D']*(r['legacy_pours']-r['moving_pours'])
  assert r['moving_ops']<=r['legacy_ops'] and r['moving_pours']<=r['legacy_pours']
 if not r['legacy']:assert r['sha256']==r['common_sha']==r['integer_sha'] and r['draw_us']==0
 if r['arm']!='render':assert r['sha256']==r['common_sha']
assert C.Counter(k[0] for k in G)==dict(rendholdnat=34,rendholdhigh12=4,rendholdhigh20=4,rendholdshort4=3,rendholdshort9=3)
A=('old','shadow','render')
for k,Q in G.items():
 expected={(x,0) for x in A}
 if 'short' in k[0]:
  expected|={(x,r) for x in ('old','render') for r in (1,2)}
  assert all(z['legacy']==z['moving']==0 for z in Q.values())
 assert set(Q)==expected and len({z['seed'] for z in Q.values()})==1
test={'max-wall-2.55':max(r['wall'] for r in R)<=2.55}
def cmp(x,y):
 d=[a-b for a,b in zip(x,y,strict=True)]
 return dict(score=sum(x),ref=sum(y),delta=sum(d),pct=100*sum(d)/sum(y),W=sum(a<0 for a in d),
             T=sum(a==0 for a in d),L=sum(a>0 for a in d),greatest=-min(0,min(d)),
             delta_after_greatest=sum(d)-min(0,min(d)),worst_pct=max(0,max(100*a/b for a,b in zip(d,y,strict=True))),
             all_worst3=all(100*a<=103*b for a,b in zip(x,y,strict=True)))
slices={}
for layer in ('all','nat','high','short'):
 R0=[v for k,v in G.items() if layer=='all' or k[0].startswith('rendhold'+layer)]
 z=slices[layer]={'count':len(R0)}
 x=[q['render',0]['cost'] for q in R0]
 for arm in A:
  Q=[d[arm,0] for d in R0]
  z[arm]={k:sum(r[k] for r in Q) for k in ('cost','common','integer','ops','pours','legacy','moving')}
  z[arm].update(legacy_ops_total=sum(r['legacy_ops'] for r in Q if r['legacy']),
                moving_ops_total=sum(r['moving_ops'] for r in Q if r['moving']),
                max_wall=max(r['wall'] for r in Q),max_draw_us=max(r['draw_us'] for r in Q),
                mean_policies=S.mean(r['policies'] for r in Q))
 for ctrl in ('own','old','shadow'):
  y=[d['render',0]['common'] if ctrl=='own' else d[ctrl,0]['cost'] for d in R0]
  w=z['vs-'+ctrl]=cmp(x,y);a,b=sum(x),sum(y)
  if layer=='all':
   test[ctrl+'-all-.75pct-and-8Wins']=400*a<=397*b and w['W']>=8
   if ctrl!='own':test[ctrl+'-all-worst3']=w['all_worst3']
  if layer=='nat':test[ctrl+'-natural-.15pct-and-4Wins']=2000*a<=1997*b and w['W']>=4
  if layer=='high':test[ctrl+'-highD-2pct-and-5Wins']=50*a<=49*b and w['W']>=5
  if layer in ('all','nat','high'):test[ctrl+'-'+layer+'-max-excluded']=w['delta_after_greatest']<0
  if layer=='short' and ctrl!='own':test[ctrl+'-short-r0-.2pct-limit']=500*a<=501*b
 if layer=='short':
  u=z['short-medians']=cmp([int(S.median(q['render',i]['cost'] for i in range(3))) for q in R0],
                          [int(S.median(q['old',i]['cost'] for i in range(3))) for q in R0])
  test['old-short-median-.2pct-and-worst3']=500*u['score']<=501*u['ref'] and u['all_worst3']
extremes={}
for ctrl in ('old','shadow','own'):
 ex=[]
 for k,Q in G.items():
  r=Q['render',0];y=r['common'] if ctrl=='own' else Q[ctrl,0]['cost']
  ex.append(dict(case='.'.join(k),seed=r['seed'],cost=r['cost'],control=y,pct=100*(r['cost']-y)/y))
 extremes[ctrl]={'worst':max(ex,key=lambda r:r['pct']),'best':min(ex,key=lambda r:r['pct'])}
short={}
for k,Q in G.items():
 if 'short' in k[0]:
  short['.'.join(k)]={f'{arm}.{rep}':{x:r[x] for x in ('cost','sha256','cpu','wall','policies')} for (arm,rep),r in Q.items()}
diag=dict(legal_unique=sum(len({r[k] for r in Q.values() for k in ('sha256','common_sha','integer_sha','legacy_sha','moving_sha') if r[k]!='-'}) for Q in G.values()),
          max_wall=max(r['wall'] for r in R),max_draw_us=max(r['draw_us'] for r in R),
          readiness_disagreement=sum(len({Q[x,0]['legacy'] for x in A})>1 for Q in G.values()))
print(json.dumps(dict(pass_gate=all(test.values()),checks=test,slices=slices,extremes=extremes,short=short,diag=diag),indent=2))
