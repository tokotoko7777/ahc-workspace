import csv,math,statistics,json,sys
from pathlib import Path
d=Path(sys.argv[1]);tags={'hold':60,'extra':30,'stress':24}
arms=('baseline','extra_queries','more_amp','local_safe','candidate')
out={};data={}
for k,n in tags.items():
    bag={}
    for p in sorted(d.glob(f'{k}-*.csv')):
        for r in csv.DictReader(p.open()):
            q=bag.setdefault(r['file'],{})
            assert r['arm'] not in q
            q[r['arm']]=r
    assert len(bag)==n and all(set(x)==set(arms) for x in bag.values())
    data[k]=list(bag.values())
data['regular']=data['hold']+data['extra']
def details(cohort):
    pack={}
    for arm in arms:
        rr=[d[arm] for d in cohort]
        pack[arm]={k:sum(int(v[k]) for v in rr) for k in ('absolute','wrong','placement','measure_cost','queries')}
        pack[arm].update(cases=len(rr),bad_cases=sum(int(v['wrong'])>0 for v in rr),
            maxwall=max(float(v['seconds']) for v in rr),maxqueries=max(int(v['queries']) for v in rr))
    return pack
def cmp(cohort,base):
    aa=[p['candidate'] for p in cohort]; bb=[p[base] for p in cohort]
    ratio=[int(a['absolute'])/int(b['absolute']) for a,b in zip(aa,bb)]
    return dict(n=len(cohort),geomean=math.exp(statistics.mean(map(math.log,ratio))),median=statistics.median(ratio),min=min(ratio),
                wtl=[sum((r>1)-(r<1)==x for r in ratio) for x in (1,0,-1)],new=sum(int(a['absolute']) for a in aa),
                old=sum(int(a['absolute']) for a in bb),
                lost_on=[dict(file=p['file'],seed=p['seed'],S=p['S'],L=p['L'],N=p['N'],oldwrong=int(q['wrong']),newwrong=int(p['wrong']),ratio=rr)
                  for p,q,rr in zip(aa,bb,ratio) if rr<.99])
for k,z in data.items():
    out[k]={'all':details(z),'comparison':{x:cmp(z,x) for x in arms[:-1]},
          'target':{x:cmp([v for v in z if int(v['baseline']['S'])>=100],x) for x in arms[:-1]},
          'hash_vs_baseline':sum(v['candidate']['stdout_sha256']==v['baseline']['stdout_sha256'] for v in z)}
# Here extra_queries spends the extra same time on tighter residual-confidence
# requirements. more_amp spends it only on weaker uniform signal/more queries.
checks={}
checks['wall']=all(o['maxwall']<3.90 and o['maxqueries']<=10000 for k in tags for o in out[k]['all'].values())
checks['target_both']=all(out[k]['target'][x]['geomean']>=1.06 for k in ('hold','extra') for x in ('baseline','more_amp','extra_queries'))
checks['regular_safety']=all(out['regular']['comparison'][x]['min']>=.75 for x in ('baseline','more_amp','extra_queries')) and (
 out['regular']['all']['candidate']['wrong']<=out['regular']['all']['baseline']['wrong']+4)
checks['stress_safety']=out['stress']['comparison']['baseline']['min']>=.60 and (
 out['stress']['all']['candidate']['wrong']<=out['stress']['all']['baseline']['wrong']+6)
out['gate']=dict(pass_check=all(checks.values()),**checks)
print(json.dumps(out,indent=2))
