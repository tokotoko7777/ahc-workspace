#!/usr/bin/env python3
"""Small reproducible score/time table, retaining paired deltas."""
from pathlib import Path
import csv,collections,statistics,sys
base=Path(sys.argv[1])
suites=[('fixed-shadow','original'),('fixed-arms','original'),('cert-fixed','original'),
('joint-fixed','verify_order'),('bound-fixed','shape'),('dev1','lazy'),('dev2','lazy'),
('dev3','lazy'),('dev4','lazy'),('dev5','lazy'),('seed-order','lazy'),('holdout','candidate'),('stress','candidate')]
for tag,ref in suites:
    p=base/(tag+'.csv')
    paths=[p] if p.is_file() else sorted(base.glob(tag+'-[0-9][0-9].csv'))
    if not paths:continue
    a=collections.defaultdict(dict)
    for f in paths:
        for x in csv.DictReader(f.open()):
            key=(x['file'],x['rep']);d=a[x['arm']];assert key not in d
            d[key]=x
    if not a:continue
    common=set.intersection(*(set(z) for z in a.values()))
    if not common:continue
    print(f'[{tag}] n={len(common)} basis={ref}')
    for label,u in a.items():
        q=a[ref]
        for k in common:assert u[k]['seed']==q[k]['seed'] and u[k]['input_sha']==q[k]['input_sha']
        d=[int(u[k]['score'])-int(q[k]['score'])for k in common]
        ds=[sum(int(u[k]['score'])-int(q[k]['score'])for k in common if int(u[k]['d'])==v)for v in range(1,5)]
        rel=[(int(u[k]['score'])-int(q[k]['score']))/int(q[k]['score']) for k in common]
        print(f'  {label} total={sum(int(u[k]["score"]) for k in common)} delta={sum(d):+} '
              f'trim={sum(d)-max(0,max(d)):+} w/t/l={sum(v>0 for v in d)}/{d.count(0)}/{sum(v<0 for v in d)} '
              f'd={ds} min%={min(rel)*100:+.4f} median%={statistics.median(rel)*100:+.4f} '
              f'same={sum(u[k]["output_sha"]==q[k]["output_sha"] for k in common)} msMax={max(float(u[k]["wall_s"])for k in common)*1000:.3f} '
              f'cpu={sum(float(u[k]["cpu_s"]) for k in common):.6f}')
