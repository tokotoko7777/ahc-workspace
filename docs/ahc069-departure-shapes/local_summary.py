#!/usr/bin/env python3
import argparse,csv,json,random,statistics
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument('dir',type=Path);p.add_argument('json',type=Path)
a=p.parse_args()
n={'dev':26,'pilot':25,'proactive':20,'matched':18,'held':48,'extra':28}
def rows(name):
 return list(csv.DictReader((a.dir/(name+'.csv')).open()))
def table(v):
 out={}
 for q in v:out.setdefault(q['seed'],{})[q['arm']]=q
 return out
key='accepted moved tested paired tripled forecasts site_changes release_changes wide_calls proactive_wins'.split()
def summ(v,b):
 ans={}
 def pct(d):
  return 100*sum(d)/sum(int(x[b]['score']) for x in v.values())
 for k in next(iter(v.values())):
  d=[int(x[k]['score'])-int(x[b]['score']) for x in v.values()]
  t=[float(x[k]['wall']) for x in v.values()]
  ans[k]=dict(raw=sum(int(x[k]['score']) for x in v.values()),delta=sum(d),pct=pct(d),
       wtl=[sum(x>0 for x in d),d.count(0),sum(x<0 for x in d)],min_diff=min(d),max_diff=max(d),
       wall_mean=statistics.mean(t),wall_median=statistics.median(t),wall_max=max(t),
       **{k0:sum(int(x[k].get(k0) or 0) for x in v.values()) for k0 in key})
 return ans
tabs={k:table(rows(k)) for k in n}
assert all(len(tabs[x])==n[x] for x in n) and len({u for x in tabs.values() for u in x})==sum(n.values())
s={k:summ(v,'control' if k in ['held','extra'] else 'strong') for k,v in tabs.items()}
s['both']=summ({**tabs['held'],**tabs['extra']},'control')
s['width']={k:summ(v,'forecast2')['candidate'] for k,v in [('held',tabs['held']),('extra',tabs['extra']),('both',{**tabs['held'],**tabs['extra']})]}
s['release']={k:summ(v,'now2')['forecast2'] for k,v in [('held',tabs['held']),('extra',tabs['extra']),('both',{**tabs['held'],**tabs['extra']})]}
R=random.Random(6988211)
raw=[[(int(z['control']['score']),int(z['candidate']['score'])) for z in tabs[k].values()] for k in ['held','extra']]
pp=[]
for _ in range(25000):
 q=[v[R.randrange(len(v))] for v in raw for _0 in v]
 b,c=sum(x for x,y in q),sum(y for x,y in q)
 pp.append(100*(c-b)/b)
pp.sort()
s['bootstrap95']=[pp[625],pp[24375]]
a.json.write_text(json.dumps(s,indent=2)+'\n')

