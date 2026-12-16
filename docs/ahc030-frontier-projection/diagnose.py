#!/usr/bin/env python3
"""Tables for the frozen chronological policy and frontier comparison."""
import sys
import csv
import re
import math
from pathlib import Path
from collections import defaultdict

def tags(rows,key,n):
    z=[0]*n
    for row in rows:
        m=re.findall(r'#'+key+r'((?: -?\d+)+)',row["comments"])
        if m:
            v=list(map(int,m[-1].split()))
            assert len(v)>=n,(key,v)
            for i in range(n): z[i]+=v[i]
    return z

def paired(rows,old,arm,g):
    p=[(a,rows[old][k]) for k,a in rows[arm].items() if k in rows[old] and g(a)]
    if not p:return
    assert all(x["input_sha256"]==y["input_sha256"] for x,y in p)
    d=[int(x["score"])-int(y["score"]) for x,y in p]
    ratio=[int(x["score"])/int(y["score"]) for x,y in p]
    x,y=sum(int(x["score"])for x,_ in p),sum(int(y["score"])for _,y in p)
    cpu=sum(float(x["cpu"])for x,_ in p),sum(float(y["cpu"])for _,y in p)
    worst=d.index(max(d))
    print(f'  {old:<13}>{arm:<13}', len(d), f'{y/1e6:.3f}->{x/1e6:.3f}',f'{100*(x/y-1):+.2f}%',
          f'{(sum(d)-min(0,min(d)))/1e6:+.3f} trim',
          f'{math.exp(sum(map(math.log,ratio))/len(ratio)):.4f} geo',
          sum(z<0 for z in d),d.count(0),sum(z>0 for z in d),
          f'{cpu[1]:.3f}->{cpu[0]:.3f} cpu',f'{d[worst]/1e6:+.3f} worst/{p[worst][0]["file"]}',
          sum(a["action_sha256"]==b["action_sha256"]for a,b in p),'same dialogue')

total=0
maximum=(0.,'')
max_rel_ops=(0.,'')
for p in map(Path,sys.argv[1:]):
    rows=defaultdict(dict)
    data=list(csv.DictReader(p.open()))
    g=p.parent.name if p.name=='scores.csv' else p.stem
    print(g)
    for a in data:
        key=(a['seed'],a['rep'])
        assert key not in rows[a["arm"]]
        rows[a["arm"]][key]=a
        assert a['solved']=='1'
        identity=f'{g}/{a["file"]}/{a["arm"]}'
        maximum=max(maximum,(float(a['seconds']),identity))
        max_rel_ops=max(max_rel_ops,(int(a['ops'])/(2*int(a['N'])**2),identity))
    total+=len(data)
    for name in rows:
        x=list(rows[name].values())
        if name=='originalSurveyed':
            print('  original eligibility (projection attempts/old ready/old missing/candidate in ready/in missing/changes ready/changes missing):', tags(x,'OC',7))
        if name.startswith(('same','bound','cool')):
            print(f'  {name:<13} policy',tags(x,'R30',11),'front',tags(x,'FRONT',10),'skipped',
                  sum((list(map(int,m[-1].split()))+[0]*11)[10] if m else 0 for r in x if (m:=re.findall(r'#FRONT((?: -?\d+)+)',r['comments']))))
    edges=[('originalSurveyed','strong'),('strongProjOpen','strongProjShadow'),
           ('sameAvailable','sameShadow'),('sameOpen','sameAvailable'),('sameUpper','sameAvailable'),
           ('boundAvailable','boundShadow'),('boundUpper','boundAvailable'),('boundAvailable','strong'),
           ('boundAvailable','heavy'),('boundShadow','sameShadow'),('heavyAvailable','heavy'),
           ('coolAvailable','coolShadow'),('coolAvailable','boundAvailable'),('coolAvailable','strong'),
           ('coolAvailable','heavy'),('coolShadow','boundShadow')]
    for name,old in edges:
        if name not in rows or old not in rows:continue
        paired(rows,old,name,lambda a:True)
        if g in ['natural','rep-natural']:
            paired(rows,old,name,lambda a:int(a['M'])>=8)
print('confirmed outcomes',total,'max wall',maximum,'max query limit fraction',max_rel_ops)
