#!/usr/bin/env python3
import argparse,csv,math,statistics,json
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument('logs',type=Path,nargs='+')
p.add_argument('--out',type=Path)
a=p.parse_args()
Z={}
for fn in a.logs:
    by={}
    for r in csv.DictReader(fn.open()):
        v=by.setdefault(r['arm'],{});assert r['file'] not in v;v[r['file']]=r
    I=set.intersection(*(set(r) for r in by.values()))
    base=by.get('old',by.get('ref',next(iter(by.values()))))
    res={}
    for label,select in (
        ('all',lambda n,d,q:True),('sparse',lambda n,d,q:q<3*n),('middle',lambda n,d,q:3*n<=q<10*n),
        ('mid-D2',lambda n,d,q:3*n<=q<10*n and d==2),('mid-D3-7',lambda n,d,q:3*n<=q<10*n and 3<=d<=7),
        ('D8+',lambda n,d,q:d>=8),('big-N',lambda n,d,q:n>=80),
        ('sparse-D2-7',lambda n,d,q:q<3*n and d<8),('middle-D8+',lambda n,d,q:3*n<=q<10*n and d>=8)):
        ids=sorted(i for i in I if select(*(int(base[i][z]) for z in ('N','D','Q'))))
        if not ids:continue
        res[label]={}
        for arm,v in by.items():
            cmp=[int(v[i]['score'])-int(base[i]['score']) for i in ids]
            ratios=[int(v[i]['score'])/int(base[i]['score']) for i in ids]
            times=[float(v[i]['sec']) for i in ids]
            p=dict(cases=len(ids),raw=sum(int(v[i]['score']) for i in ids),
                   change=sum(cmp),WTL=[sum(t<0 for t in cmp),sum(t==0 for t in cmp),sum(t>0 for t in cmp)],
                   drop_largest_improvement=sum(cmp)-min(0,min(cmp)),worst=max(cmp),
                   median_ratio=statistics.median(ratios),geo_ratio=math.exp(statistics.mean(math.log(t) for t in ratios)),
                   cpu_proxy_wall_max=max(times),wall_median=statistics.median(times),wall_total=sum(times),
                   identical_dialogues=sum(v[i]['output_sha256']==base[i]['output_sha256'] for i in ids))
            res[label][arm]=p
        if label in ('all','mid-D2','mid-D3-7'):
            print(fn.stem,label,len(ids),[(k,v['raw'],v['WTL'],round(v['geo_ratio'],4),round(v['wall_total'],2)) for k,v in res[label].items()])
    Z[fn.stem]=res
if a.out:a.out.write_text(json.dumps(Z,indent=2)+'\n')
