from pathlib import Path
import csv,json,statistics
p=Path(__file__).resolve().parent
def load_file(s):
 out={}
 for x in csv.DictReader((p/(s+'.csv')).open()):out.setdefault(x['arm'],{})[x['file']]=x
 return out
def summarize(arms):
 ids=sorted(set.intersection(*(set(x) for x in arms.values())))
 s={}
 fields="turns path goal_reveal spine_steps max_spine_edge unique_edges redraws simulations pairs selected decisions switches suffix_runs resets".split()
 for k,v in arms.items():
  s[k]={m:sum(int(v[i].get(m,'') or 0) for i in ids) for m in fields}
  s[k]|=dict(wall_max=max(float(v[i]['wall_s']) for i in ids),wall_median=statistics.median(float(v[i]['wall_s']) for i in ids))
 summary=dict(n=len(ids),arms=s,comparisons={})
 for u,ar in arms.items():
  for v,other in arms.items():
   if u==v:continue
   x=[int(ar[i]['turns'])-int(other[i]['turns']) for i in ids]
   summary["comparisons"][u+'_'+v]=dict(wtl=[sum(z>0 for z in x),x.count(0),sum(z<0 for z in x)],
       diff=sum(x),pct=100*sum(x)/s[v]['turns'],delete_one_positive=sum(x)-max(x),
       best=max(x),worst=min(x),worst_fraction=min(100*z/int(other[i]['turns']) for z,i in zip(x,ids)))
 return summary
hold={}
for sub in ('held','stress'):
 arms=load_file(sub)
 for arm,vals in arms.items():hold.setdefault(arm,{}).update({(sub,i):x for i,x in vals.items()})
results={k:summarize(load_file(k)) for k in ('dev','dev-adaptive','selection','held','stress')}
results['union']=summarize(hold)
(p/'paired-summary.json').write_text(json.dumps(results,indent=2)+'\n')
strict=results['union']['comparisons']['frozen_control']
assert results['held']['n']==40 and results['stress']['n']==36
passed=strict['pct']>=8 and strict['wtl'][0]>=38 and strict['delete_one_positive']>0 and all(results[s]['comparisons']['frozen_control']['diff']>0 for s in ('held','stress'))
print(json.dumps({'passed':passed,'held':results['held']['comparisons']['frozen_control'],'stress':results['stress']['comparisons']['frozen_control'],'union':strict},indent=2))
if not passed:raise SystemExit(3)
