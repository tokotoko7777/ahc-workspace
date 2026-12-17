#!/usr/bin/env python3
from collections import defaultdict
from statistics import mean
from pathlib import Path
import csv,json,math,sys
r=list(csv.DictReader(Path(sys.argv[1]).open()))
assert len(r)==48
g=defaultdict(dict)
for x in r:
    case=x['file']; arm=x['arm']
    assert arm not in g[case]
    g[case][arm]=x
g=list(g.values())
arms=['old','repair','total_tail','rate_tail']
assert len(g)==12 and all(set(x)==set(arms) for x in g)
assert sum(x['old']['cohort']=='natural' for x in g)==8
assert all(len({y['input_sha256'] for y in x.values()})==1 for x in g)
assert all(0<int(x['absolute']) and 0<=int(x['queries'])<=10000 for x in r)
summary={}
for a in arms:
    x=[u[a] for u in g]
    summary[a]={k:sum(int(y[k]) for y in x) for k in ['absolute','wrong','queries','measure_cost','placement']}
    summary[a]['max_wall']=max(float(y['wall']) for y in x)
pair={}
for a in arms[:-1]:
    q=[(int(x['rate_tail']['absolute']),int(x[a]['absolute'])) for x in g]
    lg=sorted(math.log(x/y) for x,y in q)
    pair[a]=dict(geom=math.exp(mean(lg)),drop_best=math.exp(mean(lg[:-1])),
                 worst=min(x/y for x,y in q),wins=sum(x>y for x,y in q),
                 ties=sum(x==y for x,y in q),losses=sum(x<y for x,y in q))
n=summary['rate_tail'];c=summary['repair']
checks={
    'all_legal_and_under_limit': max(x['max_wall'] for x in summary.values())<=3.75,
    'queries_cost': n['queries']<=1.01*c['queries'] and n['measure_cost']<=1.01*c['measure_cost'],
    'mistake_count': n['wrong']<=c['wrong'],
    'no_new_error_from_correct':not any(int(x['rate_tail']['wrong']) and not int(x['repair']['wrong']) for x in g),
    'worst_repair':pair['repair']['worst']>=.95,
    'worst_old':pair['old']['worst']>=.85,
    'vs_repair':pair['repair']['geom']>=1.003 and pair['repair']['drop_best']>1,
    'vs_total_tail':pair['total_tail']['geom']>=1.0015 and pair['total_tail']['drop_best']>1,
}
print(json.dumps(dict(passed=all(checks.values()),checks=checks,summary=summary,compared=pair),indent=2))
