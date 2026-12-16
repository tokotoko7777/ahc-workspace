#!/usr/bin/env python3
import csv,json,sys
from pathlib import Path
folder=Path(sys.argv[1])
sizes={'dev1':24,'dev2':32,'dev3':36,'dev4':24}
if (folder/'dev5.csv').is_file():sizes['dev5']=24
cases={}
for n,count in sizes.items():
    f=folder/(n+'.csv'); r={}
    for x in csv.DictReader(f.open()):
        d=r.setdefault(x['arm'],{})
        assert x['file'] not in d;d[x['file']]=x
    assert r and all(len(d)==count for d in r.values())
    cases[n]=r
base=('longtail','regraft','lazy')
routes={
    'shape_plain': [('dev1','shape3','same3'),('dev4','shape_plain','same_plain')],
    'same_plain': [('dev1','same3',None),('dev4','same_plain',None)],
    'shape_bits': [(n,'shape3','same3')for n in ('dev2','dev3','dev4','dev5')],
    'same_bits': [(n,'same3',None)for n in ('dev2','dev3','dev4')],
    'one_bits': [(n,'repr1',None)for n in ('dev2','dev3','dev5')],
    'lazy_bits': [(n,'lazy_bits',None)for n in ('dev2','dev3','dev4')],
    'shape_exposure': [(n,'shape_exposure','shape3')for n in ('dev3','dev4','dev5')],
    'joint_group': [(n,'joint_group','repr1') for n in ('dev2','dev3')],
    'joint_order': [(n,'joint_order','repr1') for n in ('dev2','dev3')],
}
def comp(a,b):
    assert a.keys()==b.keys()
    q=[]
    for k,x in a.items():
        y=b[k]
        assert x['input_sha']==y['input_sha'] and x['seed']==y['seed']
        q.append(int(x['score'])-int(y['score']))
    return dict(delta=sum(q),trim=sum(q)-max(0,max(q)),count=len(q),
                wins=sum(v>0 for v in q),tie=q.count(0),loss=sum(v<0 for v in q),
                worst=min(q),max_wall=max(float(v['wall_s'])for v in a.values()))
results={}
for name,r in routes.items():
    data={};selected=[]
    for group,arm,other in r:
        if group not in cases:continue
        a=cases[group][arm];extra=[]
        if other:extra.append(other)
        if name=='shape_exposure':extra.append('same3')
        if name=='joint_group':extra.append('joint_order')
        if name=='one_bits':extra.extend(('same3','shape3'))
        if name in ('shape_bits','shape_exposure') and 'repr1' in cases[group]:extra.append('repr1')
        refs=[*base,*extra]
        data[group]={v:comp(a,cases[group][v])for v in refs}
        if all(z['delta']>0 and z['trim']>0 and z['max_wall']<1.87 for z in data[group].values()):
            selected.append(group)
    val=sorted(min(z['trim']/z['count']for z in data[g].values())for g in selected)
    results[name]=dict(qualifies=len(val)>=2,groups=selected,details=data,margin=val[-2] if len(val)>=2 else None)
ranked=sorted(((a['margin'],x) for x,a in results.items() if a['qualifies']),reverse=True)
print(json.dumps(dict(chosen=ranked[0][1] if ranked else None,ranked=ranked,details=results),indent=2))
