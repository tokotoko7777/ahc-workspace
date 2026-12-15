import csv,math,statistics,json,sys
from pathlib import Path
d=Path(sys.argv[1])
arms=('old','more','adapt','eps_only','root_only','candidate')
z={}
for c,n in (('hold',54),('extra',36)):
    z[c]={}
    for f in sorted(d.glob(f'{c}-[0-9].csv')):
        for r in csv.DictReader(f.open()):
            q=z[c].setdefault(r['seed'],{})
            assert r['arm'] not in q
            q[r['arm']]=r
    assert len(z[c])==n
    assert all(set(x)==set(arms) for x in z[c].values())
z['all']={**z['hold'],**z['extra']}
assert len(z['all'])==90
def summary(tab):
    g={}
    for a in arms:
        v=[q[a] for q in tab]
        g[a]={'score':sum(int(r['score']) for r in v),'n':len(v),
               'max_wall':max(float(r['wall']) for r in v),'median_wall':statistics.median(float(r['wall']) for r in v)}
    return g
def pair(tab,other):
    x=[(int(v['candidate']['score']),int(v[other]['score'])) for v in tab]
    a,b=map(sum,zip(*x))
    return dict(pct=100.*(a/b-1),geo=math.exp(statistics.mean(math.log(p/q) for p,q in x)),win_tie_loss=[sum((p>q)-(p<q)==i for p,q in x) for i in (1,0,-1)])
out={}
for k,tab in z.items():
    v=list(tab.values())
    out[k]={'all':summary(v),'versus':{a:pair(v,a) for a in arms[:-1]}}
    for group,sub in [('two',[q for q in v if q['old']['M']=='2']),('multi',[q for q in v if q['old']['M']!='2'])]:
        out[k][group]={'arms':summary(sub),'versus':{a:pair(sub,a) for a in arms[:-1]}}
checks={
   'wall':all(q['max_wall']<1.70 for q in out['all']['all'].values()),
   'overall':all(out['all']['versus'][a]['pct']>=lim for a,lim in [('old',3),('more',2),('adapt',1)]),
   'both_sets':all(out[c]['versus'][a]['pct']>=0 for c in ('hold','extra') for a in ('old','more')),
   'wins':all(out['all']['versus'][a]['win_tie_loss'][0]>=45 for a in ('old','more')),
   'subgroup':all(out['all'][g]['versus'][a]['pct']>=-3 for g in ('two','multi') for a in ('old','more')),
}
out['gate']={**checks,'passed':all(checks.values())}
print(json.dumps(out,indent=2))
