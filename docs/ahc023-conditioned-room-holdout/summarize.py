import collections
import csv
import json
from pathlib import Path

HERE = Path(__file__).resolve().parent
all_results = {}
for group, n in [('holdout', 80), ('stress', 32)]:
    rows = collections.defaultdict(dict)
    files = sorted((HERE / 'results').glob(f'{group}-*.csv'))
    for f in files:
        with f.open() as fd:
            for r in csv.DictReader(fd):
                assert r['arm'] not in rows[r['file']], r['file']
                rows[r['file']][r['arm']] = r
    assert len(rows) == n and all(len(arms) == 4 for arms in rows.values())
    assert all(len({v['input_sha'] for v in arms.values()}) == 1 for arms in rows.values())
    metrics = {}
    for a in ['graph', 'longtail', 'shadow', 'late']:
        cohort=[r[a] for r in rows.values()]
        scores=[int(r['score']) for r in cohort]
        delta=[int(r['late']['score'])-int(r[a]['score']) for r in rows.values()]
        strata=collections.defaultdict(list)
        for r,d,s in zip(cohort,delta,scores):
            strata[r['d']].append((d,s))
        metrics[a]=dict(points=sum(scores),
                         wall_max=max(float(r['wall_s']) for r in cohort),
                         late_diff=sum(delta),
                         late_ratio_diff=sum(delta)/sum(scores),
                         W=sum(d>0 for d in delta),T=sum(d==0 for d in delta),L=sum(d<0 for d in delta),
                         late_minus_largest=sum(delta)-max(delta),
                         worst=min(d/s for d,s in zip(delta,scores)),
                         strata={k:sum(d for d,s in xs)/sum(s for d,s in xs) for k,xs in sorted(strata.items())})
    all_results[group]=metrics
checks={}
for arm in ['graph','longtail','shadow']:
    p=all_results['holdout'][arm]
    checks[arm]=dict(gain=p['late_ratio_diff']>=(.00025 if arm=='shadow' else .0004),
                     wins=p['W']>p['L'],largest_excluded=p['late_minus_largest']>0,
                     worst=p['worst']>=-.0125,strata=min(p['strata'].values())>=-.002,
                     replication=all_results['stress'][arm]['late_ratio_diff']>=-.0005)
checks['wall']=max(p['late']['wall_max'] for p in all_results.values())<1.85 and all(z['wall_max']<2 for p in all_results.values() for z in p.values())
passed=all(checks['wall'] if a=='wall' else all(v.values()) for a,v in checks.items())
print(json.dumps(dict(passed=passed,checks=checks,cohorts=all_results),indent=2))
