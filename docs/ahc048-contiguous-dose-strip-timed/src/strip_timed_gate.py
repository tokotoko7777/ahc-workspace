#!/usr/bin/env python3
import argparse,collections as C,csv,re,json,statistics as S
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('tsv',type=Path);a=p.parse_args()
arms=('old','render','coarse','shadow','rich')
rows=list(csv.DictReader(a.tsv.open(),delimiter='\t'));g=C.defaultdict(dict)
assert len(rows)==100
for r in rows:
 k=r['cohort'],r['case'];arm=r['arm'];assert arm not in g[k] and r['rep']=='0'
 g[k][arm]=r
 for f in ('K','T','D','cost','common','integer','ops','pours'):r[f]=int(r[f])
 for f in ('wall','cpu'):r[f]=float(r[f])
 z=r['comment'].split(' | ')[0].split()
 assert z[0]=='STRIP048'
 r.update({k:int(v) for k,v in zip(z[1::2],z[2::2],strict=True)})
 assert r['cost']<=r['common']<=r['integer'] and r['ops']<=r['T']
 if r['legacy']:
  assert r['legacy_ops']>=r['render_ops'] and r['legacy_pours']>=r['render_pours']
  assert r['legacy_cost']-r['render_cost']==r['D']*(r['legacy_pours']-r['render_pours'])
 for k in ('legacy','coarse','rich_ready'):
  assert r[k] in (0,1)
 if arm!='rich':assert r['sha256']==r['common_sha']
 assert r['final_q']<=10
assert C.Counter(k[0] for k in g)==dict(stripdevnat=10,stripdevhigh12=2,stripdevhigh20=1,
                                       stripdevshort4=1,stripdevshort9=2,stripdevmid20=2,stripdevmid13=2)
assert all(set(x)==set(arms) and len({q['seed'] for q in x.values()})==1 for x in g.values())
passed={'wall2.55':max(r['wall'] for r in rows)<=2.55}
for arm in ('coarse','shadow','rich'):passed[arm+'-coarse-ready19']=sum(r['coarse'] for r in rows if r['arm']==arm)>=19
def compare(x,y):
 d=[a-b for a,b in zip(x,y,strict=True)];a,b=sum(x),sum(y)
 return dict(score=a,baseline=b,delta=a-b,pct=100*(a-b)/b,W=sum(i<0 for i in d),T=sum(i==0 for i in d),L=sum(i>0 for i in d),
             maxgain=-min(0,min(d)),delta_without_maxgain=sum(d)-min(0,min(d)),worst=max(0,max(100*a/b for a,b in zip(d,y,strict=True))),
             worse_over_3=any(100*a>103*b for a,b in zip(x,y,strict=True)))
def layer(k):
 return next(tag for tag in ('nat','high','short','mid') if k[0].startswith('stripdev'+tag))
slices={};risks={}
for j in ('all','nat','high','short','mid'):
 R=[r for k,r in g.items() if j=='all' or layer(k)==j]
 stat=slices[j]={'count':len(R)}
 x=[r['rich']['cost'] for r in R]
 for arm in arms:
  V=[r[arm] for r in R]
  item=stat[arm]={k:sum(r[k] for r in V) for k in ('cost','pours','ops','legacy','coarse','rich_ready')}
  item.update(use=sum(r['final_q']>0 for r in V),q_hist=C.Counter(r['final_q'] for r in V),maxwall=max(r['wall'] for r in V),
              avgcpu=S.mean(r['cpu'] for r in V),max_rich_us=max(r['rich_us'] for r in V),
              legacy_pre_ops=sum(r['legacy_ops'] for r in V if r['legacy']),legacy_render_ops=sum(r['render_ops'] for r in V if r['legacy']),
              legacy_pre_cost=sum(r['legacy_cost'] for r in V if r['legacy']),legacy_render_cost=sum(r['render_cost'] for r in V if r['legacy']),
              mean_remaining_ops=S.mean(r['T']-r['ops'] for r in V))
 for arm in ('own','old','shadow','coarse','render'):
  y=[r['rich']['common'] if arm=='own' else r[arm]['cost'] for r in R]
  t=stat['vs-'+arm]=compare(x,y);b=sum(y);n=sum(x)
  if j=='all' and arm in ('own','old','shadow'):
   denom=100 if arm=='old' else 200
   passed[arm+'-aggregate-threshold']=denom*n<=(denom-1)*b and t['W']>=4
   passed[arm+'-aggregate-excluding-max']=t['delta_without_maxgain']<0
   if arm!='own':passed[arm+'-worst3']=not t['worse_over_3']
  if j=='all' and arm=='coarse':passed['coarse-no-more-than-.15-worse']=2000*n<=2003*b
  if arm in ('old','shadow') and j in ('nat','high','short','mid'):
   q={'nat':400,'high':0,'short':200,'mid':200}[j]
   passed[arm+'-'+j+'-aggregate']=q*n<=(q+1)*b if q else n<=b
for k,r in g.items():
 for a0 in ('old','shadow'):
  x,y=r['rich']['cost'],r[a0]['cost']
  d=risks.setdefault(a0,{});v=100*(x-y)/y
  if not d or v>d['pct']: risks[a0]=dict(case='.'.join(k),seed=r['rich']['seed'],cost=x,previous=y,pct=v)
print(json.dumps(dict(pass_gate=all(passed.values()),criteria=passed,slices=slices,risks=risks,
                      unique_replays=sum(len({r[k] for r in R.values() for k in ('sha256','common_sha','integer_sha')}) for R in g.values()),
                      max_wall=max(r['wall'] for r in rows)),indent=2))
