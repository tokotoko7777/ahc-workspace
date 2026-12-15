#!/usr/bin/env python3
import csv,statistics as st,sys
from pathlib import Path
for file in sys.argv[1:]:
    z=list(csv.DictReader(open(file)))
    arms=list(dict.fromkeys(r['arm'] for r in z))
    for label,good in [('all',lambda r:True),('high',lambda r:int(r['Q'])>=10*int(r['N'])),
      ('D=2',lambda r:int(r['D'])==2),('hi-D2',lambda r:int(r['D'])==2 and int(r['Q'])>=10*int(r['N'])),
      ('hi-D>=12',lambda r:int(r['D'])>=12 and int(r['Q'])>=10*int(r['N'])),('low+mid',lambda r:int(r['Q'])<10*int(r['N'])),
      ('Q<3N',lambda r:int(r['Q'])<3*int(r['N']))]:
        names={r['file'] for r in z if good(r)}
        if not names:continue
        groups={k:{r['file']:r for r in z if r['arm']==k and r['file'] in names} for k in arms}
        ref=groups[arms[0]]
        print(Path(file).name,label,len(names))
        for a,v in groups.items():
            if set(v)!=set(ref):continue
            delta=[int(v[i]['score'])-int(ref[i]['score']) for i in ref]
            tot=sum(int(r['score']) for r in v.values())
            t=[float(r['seconds']) for r in v.values()]
            d0=max(ref,key=lambda i:int(v[i]['score'])-int(ref[i]['score']))
            print(a,tot,f'{sum(delta)/(tot-sum(delta)):+.2%}',f'{sum(x<0 for x in delta)}/{sum(x==0 for x in delta)}/{sum(x>0 for x in delta)}',
              f'med/max {st.median(t):.4f}/{max(t):.4f}', 'worst',d0,ref[d0]['score'],v[d0]['score'])
