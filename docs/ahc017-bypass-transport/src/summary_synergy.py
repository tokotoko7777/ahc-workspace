#!/usr/bin/env python3
import argparse,csv,json,statistics
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('directory',type=Path);p.add_argument('--output',type=Path);a=p.parse_args()
label=['bypass+nested','bypass only','nested only','both SPT but disjoint','other','nested, initially different day']
rows={x:[] for x in label}
for f in sorted(a.directory.glob('*.csv')):
    for r in csv.DictReader(f.open()):
        k=label[int(r['band'])]
        x,y,z=(int(r[h]) for h in ('solo1','solo2','joint'))
        rows[k].append(None if min(x,y,z)<0 else z-x-y)
out={}
for name,l in rows.items():
    ok=[i for i in l if i is not None]
    out[name]=dict(n=len(l),disconnected=len(l)-len(ok),subadditive=sum(i<0 for i in ok),
        additive=sum(i==0 for i in ok),superadditive=sum(i>0 for i in ok),
        median_extra=statistics.median(ok) if ok else None,sum_extra=sum(ok))
msg=json.dumps(out,indent=2)+'\n'
if a.output:a.output.write_text(msg)
print(msg,end='')
