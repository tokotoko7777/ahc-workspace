#!/usr/bin/env python3
"""Aggregate timings, decision counts and paired case outcomes (lower is better)."""
import argparse,collections,csv,json,math,re,statistics
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument('suite',type=Path,nargs='+')
p.add_argument('--out',type=Path,required=True)
a=p.parse_args();out={}
counter_names=('proposals','accepted','frontier_live_tries','frontier_live_committed','frontier_live_deadline',
 'frontier_ns','frontier_live_ns','frontier_live_roots','frontier_roots','frontier_exact','frontier_oracle_checks',
 'frontier_live_source_reused','frontier_rows_reused','receiver_live_eligible','receiver_live_strict','receiver_live_missing',
 'frontier_pool_rows','frontier_pool_before','frontier_pool_equal','frontier_pool_checked','frontier_pool_equal_profit',
 'warm_regret_reordered','warm_regret_compared','greedy_selected','restart_accepted','scaffold_builds','scaffold_feasible','scaffold_chosen','scaffold_kept','scaffold_reserved','scaffold_rebuilt','scaffold_empty','scaffold_timeout','counterfactual_edges','counterfactual_roots','counterfactual_changed','monotone_zero_roots','monotone_zero_verified')
for f in a.suite:
 data=collections.defaultdict(dict)
 for row in csv.DictReader(f.open()):
  assert row['disconnected']=='0' and row['file'] not in data[row['arm']]
  data[row['arm']][row['file']]=row
 names=list(data);all_ids=set(data[names[0]])
 assert all(set(data[x])==all_ids for x in names)
 bands={'all':(5,30),'D5-13':(5,13),'D14-22':(14,22),'D23-30':(23,30)}
 suite={}
 for band,(lo,hi) in bands.items():
  ids=sorted(i for i in all_ids if lo<=int(data[names[0]][i]['D'])<=hi)
  if not ids:continue
  section={}
  for arm in names:
   x=[data[arm][j] for j in ids]
   counters=collections.Counter()
   for row in x:
    counters.update({k:int(v) for k,v in re.findall(r'(\w+)=(-?\d+)',row['metrics']) if k in counter_names})
   d=dict(n=len(ids),absolute=sum(int(t['score']) for t in x),cpu_s=sum(float(t['cpu']) for t in x),
     sum_wall_s=sum(float(t['wall']) for t in x),max_wall_s=max(float(t['wall']) for t in x),
     counters={k:v for k,v in counters.items()},comparisons={})
   for ref in names:
    if ref==arm:continue
    y=[data[ref][j] for j in ids]
    pairs=[(j,int(u['score']),int(v['score']),u['out_sha']==v['out_sha']) for j,u,v in zip(ids,x,y,strict=True)]
    diff=[b-c for _,b,c,_ in pairs]
    d['comparisons'][ref]=dict(ratio=sum(t[1] for t in pairs)/sum(t[2] for t in pairs),
        geomean=math.exp(statistics.mean(math.log(t[1]/t[2]) for t in pairs)),
        paired=[sum(u<0 for u in diff),diff.count(0),sum(u>0 for u in diff)],
        drop_best=sum(diff)-min(0,min(diff)),worst_relative=max(t[1]/t[2] for t in pairs),
        worst_case=max(pairs,key=lambda t:t[1]-t[2])[0],identical_outputs=sum(t[3] for t in pairs))
   section[arm]=d
  suite[band]=section
 out[f.stem]=suite
a.out.write_text(json.dumps(out,indent=2)+'\n')
