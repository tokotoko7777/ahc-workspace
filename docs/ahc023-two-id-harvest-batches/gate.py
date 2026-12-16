#!/usr/bin/env python3
"""Evaluate only preregistered holdout/stress findings, never tune on either."""
import csv,json,re,statistics,sys
from pathlib import Path
folder=Path(sys.argv[1]);selected=sys.argv[2];refs=sys.argv[3:]
assert len(refs)>=2 and selected not in refs
cohorts={"holdout":64,"stress":32}
out={}
def fail(row):
    m=row['metrics']
    if re.search(r'(?:(?:^|\s)(?:fallback|route_fallback)=1(?:\s|$)|\bGATE\s+\d+\s+\d+\s+\d+\s+1(?:\s|$))',m):
        return True
    # The tag-free final fallback restores initial area even when the
    # preceding timed passes logged positive gains. Check known live arms.
    q={k:int(v) for k,v in re.findall(r'\b(\w+)=(-?\d+)',m)}
    keys=('tree_area','append_pts','repack_pts','witness_gain')
    return all(k in q for k in (*keys,'area')) and q['area']!=sum(q[k] for k in keys)
for name,n in cohorts.items():
    grouped={}
    for row in csv.DictReader((folder/f'{name}.csv').open()):
        a=row['arm'];t=grouped.setdefault(a,{})
        k=row['file'];assert k not in t and row['rep']=='0';t[k]=row
    cand=grouped[selected];assert len(cand)==n
    c=all(float(x['wall_s'])<1.87 and not fail(x) for x in cand.values())
    coverage={d:0 for d in range(1,5)}
    for x in cand.values():coverage[int(x['d'])]+=1
    assert all(v==n//4 for v in coverage.values())
    out[name]={'cases':n,'max_runtime':max(float(x['wall_s']) for x in cand.values()),
               'valid_scores':sum(not fail(x) for x in cand.values()),'passes_limits':c,'comparators':{}}
    for ref in refs:
        p=grouped[ref];assert p.keys()==cand.keys()
        xx=[];rel=[];grp={d:[] for d in range(1,5)}
        for k,v in cand.items():
            t=p[k]
            assert v['input_sha']==t['input_sha'] and v['seed']==t['seed']
            z=int(v['score'])-int(t['score'])
            xx.append(z);rel.append(z/int(t['score']))
            grp[int(v['d'])].append(z)
        out[name]['comparators'][ref]=dict(
            total=sum(int(v['score']) for v in cand.values()),
            baseline=sum(int(v['score']) for v in p.values()),
            delta=sum(xx),drop_best=sum(xx)-max(0,max(xx)),wtl=[sum(i>0 for i in xx),xx.count(0),sum(i<0 for i in xx)],
            worst_percent=round(min(rel)*100,8),median_percent=round(statistics.median(rel)*100,8),
            by_d={d:sum(k) for d,k in grp.items()})
flags={}
for ref in refs:
    tt=[out[k]['comparators'][ref] for k in cohorts]
    flags[ref]=all(v['delta']>0 and v['drop_best']>0 for v in tt) and sum(v['wtl'][0] for v in tt)>sum(cohorts.values())/2
passed=all(flags.values()) and all(out[k]['passes_limits'] for k in cohorts)
print(json.dumps(dict(candidate=selected,references=refs,pass_vs=flags,eligible=passed,cohorts=out),indent=2))
