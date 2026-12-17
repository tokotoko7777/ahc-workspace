#!/usr/bin/env python3
"""Recompute two-meal paired totals, work, physical divergence and fixed progress gate."""
from collections import Counter
import argparse, json
from pathlib import Path

def summarize(rows):
    arms=('old','early','late')
    fields=('cost','turn','error','missing','cuts')
    result={n:{k:sum(r['score'][n][k] for r in rows) for k in fields} for n in arms}
    for a in result.values(): assert a['cost']==a['turn']+10000*a['error']+20000*a['missing']
    w=[j for r in rows for j in r['tree']['windows']]
    stats={k:sum(v[k] for v in w) for k in ('first','first_early','leaves','leaves_early','queue_first','queue_second','K','selected_union')}
    for k in ('queue_suffix','children_suffix','repairs_suffix','new_parents','distinct_from_early','improving_leaves'):
        stats[k]={n:sum(v['arms'][i][k] for v in w) for i,n in enumerate(arms[1:])}
    stats['windows']=len(w)
    stats['different_windows']=sum(v['arms'][1]['distinct_from_early']>0 for v in w)
    stats['truncated_windows']=sum(v['first']>v['first_early'] for v in w)
    stats['same_solver_output']=sum(r['score']['early']['sha256']==r['score']['late']['sha256'] for r in rows)
    d=[r['score']['early']['cost']-r['score']['late']['cost'] for r in rows]
    onewin=[r for r in rows if r['score']['late']['cost']<r['score']['early']['cost']]
    # To certify a pruned parent without per-leaf eligibility metadata, a sufficient case
    # is every candidate of the winning window deriving from an eliminated first state.
    pruned_witness=[]
    for r in onewin:
        win=next(v for v in r['tree']['windows'] if v['arms'][1]['cost']==r['score']['late']['cost'])
        if win['K']==win['arms'][1]['new_parents'] and win['K']>0:
            pruned_witness.append(r['case'])
    paired=dict(wins=sum(x>0 for x in d),ties=d.count(0),losses=sum(x<0 for x in d),
                total=sum(d),omitting_best=sum(d)-max(d,default=0),
                worst_regression=max((max(0,-x) for x in d),default=0),
                pruned_witness_sufficient_only=pruned_witness)
    gate=dict(wins=paired['wins']>=3,one_percent=100*sum(d)>=result['early']['cost'],
              omitting_best=paired['omitting_best']>0,largest_regression=paired['worst_regression']<=20000,
              suffix_queue_budget=100*stats['queue_suffix']['late']<=110*stats['queue_suffix']['early'])
    return dict(totals=result,stats=stats,paired=paired,gate_before_pruned_witness=gate,
                cases=[dict(case=r['case'],late_minus_early={k:r['score']['late'][k]-r['score']['early'][k] for k in fields}) for r in rows])

if __name__=='__main__':
    a=argparse.ArgumentParser(description=__doc__)
    a.add_argument('summary',type=Path)
    print(json.dumps(summarize(json.loads(a.parse_args().summary.read_text())),indent=2))
