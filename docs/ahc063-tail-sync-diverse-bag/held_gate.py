"""Evaluate the frozen AHC063 decision gate; use only the new heldouts."""
import csv,statistics,json,sys
from pathlib import Path
p=Path(sys.argv[1])
fresh='--recheck' in sys.argv
arms=('base','control','candidate') if fresh else ('base','control','diverse_only','candidate')
by={}
for c,n in ([('hold',48),('extra',32)] if fresh else [('hold',46),('extra',26)]):
    by[c]={}
    for f in sorted(p.glob(f'{c}-*.csv')):
        for r in csv.DictReader(f.open()):
            z=by[c].setdefault(r['seed'],{})
            assert r['arm'] not in z
            z[r['arm']]=r
    assert len(by[c])==n
    assert all(set(g)==set(arms) for g in by[c].values())

def is_dense(r):return 5*int(r['M'])>=3*int(r['N'])**2
def summary(tab):
    res={}
    for a in arms:
        q=[g[a] for g in tab]
        res[a]={'n':len(q),'cost':sum(int(g['cost']) for g in q),'perfect':sum(g['perfect']=='True' for g in q),
                'max_ms':max(float(g['ms']) for g in q),'median_ms':statistics.median(float(g['ms']) for g in q)}
    return res
def pair(tab,a,b):
    z=[(int(d[a]['cost']),int(d[b]['cost'])) for d in tab]
    aa,bb=map(sum,zip(*z));perf=[(x,y) for x,y in z if x<10000 and y<10000]
    return dict(cases=len(z),diff=bb-aa,before=aa,after=bb,pct=100.*(bb-aa)/aa,
                wtl=[sum((y>x)-(y<x)==v for x,y in z) for v in (-1,0,1)],
                shared_exact={'n':len(perf),'w':sum(y<x for x,y in perf),'l':sum(y>x for x,y in perf),
                'pct':100.*sum(y-x for x,y in perf)/sum(x for x,y in perf) if perf else None,'before':sum(x for x,y in perf),'after':sum(y for x,y in perf)})
d={}
allv=[g for t in by.values() for g in t.values()]
for c,t in (*by.items(),('all',{str(i):g for i,g in enumerate(allv)})):
    r=list(t.values());s=[g for g in r if is_dense(g['base'])]
    d[c]={'arms':summary(r),'dense':summary(s),'comparisons':{x:pair(r,x,'candidate') for x in arms[:-1]}}
ls=d['all']['comparisons']
checked=['base','control']
ok_all=all(r['max_ms']<1960 for r in d['all']['arms'].values())
ok_dense=all(d[k]['dense']['candidate']['cost']<=d[k]['dense'][x]['cost'] for k in by for x in checked)
score=ok_all and ok_dense and all(ls[x]['pct']<=-.75 and ls[x]['wtl'][0]>=ls[x]['wtl'][2] for x in checked)
steps=ok_all and ok_dense and all(ls[x]['diff']<=0 and d['all']['arms']['candidate']['perfect']>=d['all']['arms'][x]['perfect']
         and ls[x]['shared_exact']['w']>=10 and ls[x]['shared_exact']['pct']<=-1 for x in checked)
d['gate']={'passes':score or steps,'score':score,'steps':steps,'all_legal_timed':ok_all,'dense_nondegradation_both':ok_dense}
print(json.dumps(d,indent=2))
