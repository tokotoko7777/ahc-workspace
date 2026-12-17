#!/usr/bin/env python3
import csv,hashlib,json,sys,statistics as st
from pathlib import Path
from collections import defaultdict
root=Path(sys.argv[1])
tag=root.name
tables=root/'results'
arms=('old','hard','exact','shadow','proxy','direct')
if sys.argv[2] == 'tri':
    arms=('old','hard','tri','trishadow','triproxy','tridirect')
if sys.argv[2]=='cover':
    arms=('old','hard','pair','pairshadow','tri','trishadow')
files=list(csv.DictReader(open(root/'cohort.csv'))) if (root/'cohort.csv').exists() else json.loads((root/'manifest.json').read_text())
manifest={x['file']:x for x in files}
nested=defaultdict(dict)
plan=None
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
for f in tables.glob('*/cases.csv'):
    m=json.loads(f.with_name('plan.json').read_text())
    assert m['manifest']==sha(root/'manifest.json') and m['locked'] and len(m['cpu'])==1
    ident={k:v for k,v in m.items() if k not in ('start','end')}
    if plan is None:plan=ident
    else:assert plan==ident
    for r in csv.DictReader(f.open()):
        name=r['file'];arm=r['arm']
        assert arm in arms and arm not in nested[name]
        assert r['sha256']==manifest[name]['sha256'] and int(r['seed'])==int(manifest[name]['seed'])
        assert 0<float(r['wall'])<6 and int(r['score'])>0 and r['disconnected']=='0'
        vals={}
        for chunk in r['metrics'].split():
            if '=' in chunk:
                k,v=chunk.split('=',1)
                try:vals[k]=int(v)
                except ValueError:pass
        r['numeric']=vals
        nested[name][arm]=r
assert set(manifest)==set(nested)
for a in nested.values():assert set(a)==set(arms) and {int(v['order']) for v in a.values()}==set(range(len(arms)))
rows=[v for k,v in sorted(nested.items())]
def measures(pack):
    out={}
    for a in arms:
        data=[p[a] for p in pack]
        turns=defaultdict(int)
        wall=[float(x['wall']) for x in data]
        for v in data:
            for k,d in v['numeric'].items():
                if k.startswith(('pair_','cover_','covered_')) or k in ('checked','accepted','proposals'):turns[k]+=d
        out[a]=dict(score=sum(int(r['score']) for r in data),max_wall=max(wall),mean_wall=st.mean(wall),telemetry=dict(turns))
    return out
def cmp(a,b,pack):
    av=[int(r[a]['score']) for r in pack];bv=[int(r[b]['score']) for r in pack]
    d=[y-x for x,y in zip(av,bv)]
    ids=[i for i,z in enumerate(d) if z==min(d)];i=ids[0]
    worst=max(range(len(d)),key=lambda i:av[i]/bv[i])
    return dict(delta=sum(d),gain=sum(d)/sum(bv),
       wtl=[sum(z>0 for z in d),d.count(0),sum(z<0 for z in d)],
       without_best=sum(d)-max(d),geomean=1.-st.geometric_mean(x/y for x,y in zip(av,bv)),same=sum(p[a]['out_sha']==p[b]['out_sha'] for p in pack),
       worst_absolute=[pack[i][a]['file'],av[i],bv[i],d[i]],worst_ratio=[pack[worst][a]['file'],av[worst]/bv[worst]-1])
pairs=[(a,b) for a in arms[2:] for b in arms if a!=b]
bands={'all':rows}
for n,pred in [('D5-13',lambda d:d<=13),('D14-22',lambda d:14<=d<=22),('D23-30',lambda d:23<=d)]:
    q=[g for g in rows if pred(int(g['old']['D']))]
    if q:bands[n]=q
z={key:dict(n=len(v),arms=measures(v),pairs={a+'-'+b:cmp(a,b,v) for a,b in pairs}) for key,v in bands.items()}
print(json.dumps(z,indent=2))
