#!/usr/bin/env python3
from pathlib import Path
import argparse,csv,json,math,statistics
p=argparse.ArgumentParser()
p.add_argument('results',type=Path)
p.add_argument('freeze',type=Path)
a=p.parse_args();m=json.loads(a.freeze.read_text())
assert m['frozen'] and m['library_readback']
refs=m['references']
def active(z):
    n,d,q=map(int,(z['N'],z['D'],z['Q']))
    assert m['scope'] in ('alllowmid','D3to7','D2')
    return q<10*n and (m['scope']=='alllowmid' or m['scope']=='D3to7' and 3<=d<=7 or m['scope']=='D2' and d==2)
def load(file,num):
    b={}
    for z in csv.DictReader((a.results/(file+'.csv')).open()):
        b.setdefault(z['arm'],{})[z['file']]=z
    assert set(b)=={'candidate',*refs} and all(len(z)==num for z in b.values())
    for z in b.values():
        assert z.keys()==b['candidate'].keys()
        assert all(z[k]['input_sha256']==b['candidate'][k]['input_sha256'] and z[k]['seed']==b['candidate'][k]['seed'] for k in z)
    return b
def paired(b,r,scope):
    k=sorted(z for z,v in b['candidate'].items()if scope(v))
    assert k
    x=[int(b['candidate'][i]['absolute'])for i in k]; y=[int(b[r][i]['absolute']) for i in k]
    d=[u-v for u,v in zip(x,y,strict=True)]
    return dict(n=len(k),now=sum(x),old=sum(y),delta=sum(d),trim=sum(d)-min(0,min(d)),
                geo=math.exp(statistics.mean(math.log(u/v)for u,v in zip(x,y,strict=True))),
                w=sum(i<0 for i in d),t=d.count(0),l=sum(i>0 for i in d),worst=max(u/v for u,v in zip(x,y,strict=True)),
                harm=any(di>max(100000,.4*old) for di,old in zip(d,y,strict=True)))
out={'eligible':False,'source_sha256':m['source_sha256'],'references':refs,'cohorts':{}}
ok=True;wtl={r:0 for r in refs}
cohorts=[('held-d2-natural',150),('held-d2-focus',96),('held-d2-stress',40),('held-natural',150),('high-guard',24)] if m['scope']=='D2' else [('held-natural',150),('held-focus',96),('stress',40),('high-guard',24)]
for group,n in cohorts:
    b=load(group,n)
    c=b['candidate'];old=b['incumbent']
    time=max(float(z['seconds']) for z in c.values())
    unchanged=sum(z['normal_sha']==old[k]['normal_sha'] for k,z in c.items() if not active(z))
    outside=sum(not active(z)for z in c.values())
    ok&=time<1.85 and unchanged==outside
    if group!='high-guard':
        p0={r:paired(b,r,active)for r in refs}
        pf={r:paired(b,r,lambda x:True)for r in refs}
        groups={}
        for r in refs:
            z=p0[r]
            if group in ('held-focus','held-d2-focus','held-d2-natural') or group=='held-natural' and m['scope']!='D2':
                ok&=z['delta']<0 and z['trim']<0 and z['geo']<1
                wtl[r]+=z['w']-z['l']
            if group in ('stress','held-d2-stress') and r=='incumbent':
                ok&=z['now']<=1.05*z['old'] and not z['harm']
            for k,v in [('low',lambda x:x['band']=='low'),('mid',lambda x:x['band']=='mid'),
                        ('D2',lambda x:int(x['D'])==2),('D3to7',lambda x:3<=int(x['D'])<=7),
                        ('D8plus',lambda x:int(x['D'])>=8)]:
                 if any(v(x) for x in c.values()):groups.setdefault(r,{})[k]=paired(b,r,v)
    else:p0={};pf={};groups={}
    out['cohorts'][group]=dict(size=n,max_time=time,protected=outside,protected_exact=unchanged,
                              active=p0,full=pf,subgroups=groups)
out['net_wins']=wtl
out['eligible']=bool(ok and all(x>0 for x in wtl.values()))
print(json.dumps(out,indent=2)+'\n')
