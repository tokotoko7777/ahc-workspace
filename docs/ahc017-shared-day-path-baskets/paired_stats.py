#!/usr/bin/env python3
"""Summarize exact scores, robust paired relative measures and quality/time by D and capacity."""
import argparse,csv,math,statistics,json,re
from collections import Counter
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('logs',type=Path,nargs='+');p.add_argument('--out',type=Path);p.add_argument('--reference');a=p.parse_args()
report={}
for f in a.logs:
    scores={}
    for row in csv.DictReader(f.open()):
        key=row['arm'];m=scores.setdefault(key,{})
        assert row['file'] not in m;m[row['file']]=row
    ids=sorted(set.intersection(*(set(v) for v in scores.values())))
    if not ids:continue
    base=a.reference or next(iter(scores.keys()));ref=scores[base]
    res=dict(reference=base,cohorts={})
    for title,cond in (('all',lambda d,n,m,k:True),('D5-13',lambda d,n,m,k:d<=13),
                       ('D14-22',lambda d,n,m,k:14<=d<=22),('D23-30',lambda d,n,m,k:d>=23),
                       ('tight',lambda d,n,m,k:4*k<=5*((m+d-1)//d)),
                       ('loose',lambda d,n,m,k:4*k>5*((m+d-1)//d)),
                       ('sparse',lambda d,n,m,k:10*m<25*n),('dense',lambda d,n,m,k:10*m>=25*n)):
        choose=[i for i in ids if cond(*(int(ref[i][x]) for x in ('D','N','M','K')))]
        if not choose:continue
        section={}
        for name,arm in scores.items():
            pairs=[(i,int(arm[i]['score']),int(ref[i]['score'])) for i in choose]
            diff=[(i,x-y) for i,x,y in pairs]
            sorted_diff=sorted(diff,key=lambda r:r[1]);best=sorted_diff[0];worst=sorted_diff[-1]
            ratio=[x/y for _,x,y in pairs]
            logs=[math.log(x) for x in ratio]
            sigma=Counter()
            for i in choose:
                for k,x in re.findall(r'([a-zA-Z_0-9]+)=(-?\d+)',arm[i].get('metrics','')):sigma[k]+=int(x)
            section[name]=dict(n=len(pairs),raw=sum(x for _,x,_ in pairs),ref=sum(y for _,_,y in pairs),
                               geo=math.exp(statistics.mean(logs)),median_ratio=statistics.median(ratio),
                               WTL=[sum(x<0 for _,x in diff),sum(x==0 for _,x in diff),sum(x>0 for _,x in diff)],
                               max_wall=max(float(arm[i]['wall']) for i in choose),
                               sum_wall=sum(float(arm[i]['wall']) for i in choose),
                               sum_cpu=sum(float(arm[i]['cpu']) for i in choose),
                               unchanged=sum(arm[i]['out_sha']==ref[i]['out_sha'] for i in choose),
                               drop_top=sum(x for _,x in diff)-min(0,best[1]),best=best,worst=worst,
                               scaled_inverse=sum(1/x for x in ratio)/len(ratio),counters=dict(sigma))
        res['cohorts'][title]=section
    report[f.stem]=res
    print(f.stem,base,len(ids),[(k,v['raw'],v['WTL'],round(v['geo'],5),v['drop_top'],
            round(v['sum_cpu'],2),round(v['max_wall'],3)) for k,v in res['cohorts']['all'].items()])
if a.out:a.out.write_text(json.dumps(report,indent=2)+'\n')
