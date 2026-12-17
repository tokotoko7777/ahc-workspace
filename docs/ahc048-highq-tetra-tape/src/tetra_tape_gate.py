#!/usr/bin/env python3
from pathlib import Path
import argparse,csv,collections as C,statistics as S,math,json
p=argparse.ArgumentParser();p.add_argument('root',type=Path);a=p.parse_args()
R=list(csv.DictReader((a.root/'stats.tsv').open(),delimiter='\t'))
assert len(R)==66
G=C.defaultdict(dict)
for x in R:
 for k,v in tuple(x.items()):
  if k not in ('mode','cohort','case','sha256','seed'):
   x[k]=float(v) if k in ('cpu','wall','color_error','free_min_sum','caps_min_sum') else int(v)
 G[x['cohort'],x['case']][x['mode']+str(x['q'])]=x
assert C.Counter(k[0] for k in G)=={'tetra-tape-nat':5,'tetra-tape-wide':3,'tetra-tape-short':3}
res={}
for group in ['all','nat','wide','short']:
 V=[r for k,r in G.items() if group=='all' or group in k[0]]
 comp=res[group]={}
 for arm in ('fast19','brute19','fast95','brute95','diag19','diag95'):
  A=[x[arm] for x in V]
  k=comp[arm]={f:sum(r[f] for r in A) for f in ('estimate','mixed','asked','skip_pure','skip_budget','not_asked',
    'pours','ops','toggles','forced','lost_weight','lost_value','free_min_sum','caps_min_sum','color_error','left_units',
    'seam_open','seam_cut','refill_close','discard')}
  k.update(maxcpu=max(r['cpu'] for r in A),maxwall=max(r['wall'] for r in A),maxrss=max(r['rss'] for r in A))
  if arm.startswith('diag'):k['mean_support_fraction']=sum(r['feasible_sum'] for r in A)/(1000*len(A)*math.comb(A[0]['q']+3,3))
 for arm in ('fast19','brute19','brute95'):
  old=[r[arm]['estimate'] for r in V];new=[r['fast95']['estimate'] for r in V]
  d=[a-b for a,b in zip(new,old,strict=True)];w=sum(x<0 for x in d)
  comp['vs-'+arm]=dict(W=w,T=sum(x==0 for x in d),L=sum(x>0 for x in d),delta=sum(d),pct=100*sum(d)/sum(old),
           max_excluded=sum(d)-min(0,min(d)),worst_pct=max(0,*[100*a/b for a,b in zip(d,old,strict=True)]))
 p,q=comp['diag19'],comp['diag95']
 comp['decompose']=dict(free_gain=p['free_min_sum']-q['free_min_sum'],
      capped_gain=p['caps_min_sum']-q['caps_min_sum'],
      extra_penalty=(q['caps_min_sum']-q['free_min_sum'])-(p['caps_min_sum']-p['free_min_sum']),
      old_mintrue_lost_rate=p['lost_value']/(len(V)*1000),new_mintrue_lost_rate=q['lost_value']/(len(V)*1000))
v=res['all'];r=v['vs-fast19']
g={'completion9':sum(x['fast95']['asked']>=950 for x in G.values())>=9,
   'overall-.5pct':200*v['fast95']['estimate']<=199*v['fast19']['estimate'],
   'wins6':r['W']>=6, 'largest_gain_excluded':r['max_excluded']<0, 'worst8':r['worst_pct']<=8}
out=dict(gate=all(g.values()),criteria=g,slices=res)
(a.root/'summary.json').write_text(json.dumps(out,indent=2)+'\n')
print(json.dumps(out,indent=2))
