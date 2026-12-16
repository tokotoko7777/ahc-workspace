#!/usr/bin/env python3
from pathlib import Path
import argparse,csv,json
p=argparse.ArgumentParser();p.add_argument('metrics',type=Path);a=p.parse_args()
def load(file,n):
    d={}
    for r in csv.DictReader((a.metrics/(file+'.csv')).open()):
        k=r['file'];q=d.setdefault(r['arm'],{})
        assert k not in q;q[k]=r
    assert all(len(x)==n for x in d.values())
    return d
def comp(z,x,y):
    c,base=z[x],z[y];assert c.keys()==base.keys()
    diff=[]
    for k in c:
        assert c[k]['input_sha']==base[k]['input_sha']
        diff.append(int(c[k]['score'])-int(base[k]['score']))
    return dict(n=len(diff),delta=sum(diff),drop_best=sum(diff)-max(0,max(diff)),
                wins=sum(d>0 for d in diff),ties=diff.count(0),loss=sum(d<0 for d in diff),
                output_equal=sum(c[k]['output_sha']==base[k]['output_sha'] for k in c))
def stable(p):
    return p['delta']>0 and p['drop_best']>0
v1=load('dev1-sync',24);v2=load('dev2-stagger',32);v3=load('dev3-construction',40)
v4=load('dev4-gated',20);v5=load('dev5-confirm',20);aisle=load('aisle-isolation',14)
context={}
variants={
'young_seq_long':[(v3,'sequential','dev3'),(v5,'sequential','dev5')],
'island_young':[(v4,'island','dev4'),(v5,'island_stagger','dev5')],
'island_seq':[(v4,'island_seq','dev4'),(v5,'island_seq','dev5')],
}
for name,u in variants.items():
    context[name]={'natural':{f'{t}-{r}':comp(z,v,r) for z,v,t in u for r in ('longtail','speed')}}
    if name.startswith('island'):
        k='island' if name=='island_young' else 'island_seq'
        context[name]['topology']={x:comp(aisle,k,x) for x in ('speed','island_seq') if k!=x}
    q=context[name]
    q['ok']=all(stable(v) for v in [*q['natural'].values(),*q.get('topology',{}).values()])
admit=[k for k,q in context.items() if q['ok']]
if admit:
    choice=max(admit,key=lambda k:(min(v['drop_best']/v['n'] for v in context[k]['natural'].values()),k))
else:choice=None
test_speed=load('fixed-reverse-and-speed',12)
speed_exact=comp(test_speed,'indexed','old')
blspeed={k:comp(z,'speed','longtail') for k,z in [('dev3',v3),('dev4',v4),('dev5',v5)]}
if choice is None and all(stable(v) for v in blspeed.values()) and speed_exact['output_equal']==12:
    choice='speed'
blold={f'{k}-{r}':comp(z,'longtail',r) for k,z in [('dev1',v1),('dev2',v2)] for r in ('prior_index','deadw')}
if choice is None and all(stable(v) for v in blold.values()):
    choice='longtail'
print(json.dumps(dict(chosen=choice,structures=context,speed=blspeed,speed_fixed=speed_exact,
                      previous_allocation=blold),indent=2))
