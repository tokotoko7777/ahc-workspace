#!/usr/bin/env python3
import csv,json,re,statistics,sys
from collections import Counter
from pathlib import Path
meta={r['file']:r for r in csv.DictReader(open(sys.argv[1]))}
base=sys.argv[2]
for f in sys.argv[3:]:
    rs=list(csv.DictReader(open(f)))
    groups={k:{r['file']:r for r in rs if r['arm']==k} for k in dict.fromkeys(r['arm'] for r in rs)}
    keys=groups[base].keys()
    if any(a.keys()!=keys for a in groups.values()):
        print(f,'partial results');continue
    for tag,fn in [('all',lambda r:True),('dense90',lambda r:int(r['M'])>=90),('sparse45',lambda r:int(r['M'])<45),
          *[(p,lambda r,p=p:r['profile']==p) for p in ['natural','dense','maze','few','many','sparse']]]:
        ids=[i for i in keys if fn(meta[i])]
        if not ids:continue
        print(Path(f).parent.name,tag,len(ids),flush=True)
        for a,v in groups.items():
            z=groups[base];u=[int(v[i]['score'])-int(z[i]['score']) for i in ids]
            tot=sum(int(v[i]['score']) for i in ids)
            sec=[float(v[i]['seconds'])for i in ids]
            w=Counter((x>0)-(x<0) for x in u)
            worst=ids[u.index(max(u))]
            co=Counter()
            if tag=='all':
                for i in ids:
                    for k,n in re.findall(r'(\w+)=(-?\d+)',v[i]['metrics']):
                        if k.startswith(('stage','patch','bfs','tree','forest','join','single','cargo','schedule')):co[k]+=int(n)
            print(a,tot,f'{sum(u):+}','/'.join(str(w[k]) for k in (-1,0,1)),
                f'sec median/max={statistics.median(sec):.4f}/{max(sec):.4f}',f'worst={worst}:{max(u):+}',dict(co))
