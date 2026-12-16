#!/usr/bin/env python3
"""Compact paired report, including strongest control, guard-rail case and strata."""
import csv,json,statistics,sys
from pathlib import Path
folder=Path(sys.argv[1])
mapping=[
('batch-fixed','old'),
('fixed-counterfactual','plain'),
('fixed-reverse-and-speed','old'),
('fixed-island-graph','speedy'),
('dev1-sync','longtail'),
('dev2-stagger','longtail'),
('dev3-construction','longtail'),
('dev4-gated','longtail'),
('aisle-isolation','speed'),
('dev5-confirm','longtail'),
('holdout','candidate'),
('stress','candidate')]
for title,ref in mapping:
    cp=folder/(title+'.csv')
    if not cp.is_file():continue
    rows={}
    for r in csv.DictReader(cp.open()):
        m=rows.setdefault(r['arm'],{});assert r['file'] not in m
        m[r['file']]=r
    if ref not in rows:continue
    print(f'\n{title} reference={ref} cases={len(rows[ref])}')
    for n,a in rows.items():
        if a.keys()!=rows[ref].keys():continue
        mask=[]
        for k,b in rows[ref].items():
            q=a[k];assert q['input_sha']==b['input_sha']
            mask.append((q,b,int(q['score'])-int(b['score'])))
        d=[x[2] for x in mask]
        worst=min(mask,key=lambda a:a[2])
        by=[sum(z for x,y,z in mask if int(x['d'])==i) for i in range(1,5)]
        rel=[100*z/int(y['score']) for x,y,z in mask]
        print(f"{n} total={sum(int(x['score']) for x in a.values())} change={sum(d):+} "
            f"dropbest={sum(d)-max(0,max(d)):+} wtl={sum(i>0 for i in d)}/{d.count(0)}/{sum(i<0 for i in d)} "
            f"d1234={','.join(map(str,by))} medianPct={statistics.median(rel):+.4f} "
            f"minPct={min(rel):+.4f} worst={worst[0]['file']}:{worst[2]} "
            f"cpu={sum(float(x['cpu_s']) for x in a.values()):.6f}s "
            f"max={max(float(x['wall_s']) for x in a.values()):.7f}s "
            f"same={sum(x['output_sha']==y['output_sha'] for x,y,z in mask)}")
