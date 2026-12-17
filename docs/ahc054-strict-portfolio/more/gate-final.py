import csv,json,statistics,sys,hashlib,math
from pathlib import Path
root=Path(sys.argv[1]); frozen=json.loads((root/'FREEZE.json').read_text())
cohorts={}; seen=set()
arms=frozen['arms']; trial='candidate'
for key,n in frozen['samples'].items():
    path=root/key/'compare.csv'
    rows={}
    for x in csv.DictReader(path.open()):
        s=x['seed'];u=rows.setdefault(s,{})
        assert x['arm'] in arms and x['arm'] not in u and x['rep']=='0'
        assert 0<float(x['wall_s'])<2 and int(x['score'])>0
        assert len(x['output_sha'])==64 and len(x['replay_sha'])==64
        u[x['arm']]=x
    assert len(rows)==n
    assert not seen.intersection(rows);seen.update(rows)
    assert all(set(r)==set(arms) and len({v['input_sha'] for v in r.values()})==1 for r in rows.values())
    cohorts[key]=list(rows.values())
cohorts['ordinary']=[*cohorts['A'],*cohorts['B']]
cohorts['all']=[*cohorts['ordinary'],*cohorts['E']]
for lab in ('large-open','large-dense'):
    cohorts[lab]=[a for a in cohorts['E'] if a['old']['layer']==lab]
    assert len(cohorts[lab])*2==len(cohorts['E'])
def comparator(x,b):
    p=[int(r[b]['score']) for r in x];q=[int(r[trial]['score']) for r in x]
    z=[y-x for x,y in zip(p,q,strict=True)]
    k=max(range(len(z)),key=lambda i:z[i])
    w=min(range(len(z)),key=lambda i:q[i]/p[i])
    low=[r[b]['idx'] for r,x,y in zip(x,p,q,strict=True) if x-y>max(300,.52*x)]
    return dict(count=len(z),pct=(sum(q)/sum(p)-1)*100,gain=sum(z),drop_max_gain=sum(z)-z[k],
        median_ratio=statistics.median(y/x for x,y in zip(p,q,strict=True)),worst_pct=(q[w]/p[w]-1)*100,
        worst_abs=min(z),worst_file=x[w][b]['idx'],bad_tails=low,
        wtl=[sum((d>0)-(d<0)==h for d in z) for h in (1,0,-1)])
report={}
for k,v in cohorts.items():
    report[k]=dict(n=len(v),compare={a:comparator(v,a) for a in arms if a!=trial},
      raw={a:sum(int(r[a]['score']) for r in v) for a in arms},
      path={a:sum(int(r[a]['path']) for r in v) for a in arms},
      max_wall={a:max(float(r[a]['wall_s']) for r in v) for a in arms})
s=report;expected=frozen['gate']; comp=[a for a in arms if a not in ('old',trial)]
checks={
  'ordinary_old8':s['ordinary']['compare']['old']['pct']>=8.0,
  'ordinary_strong3':all(s['ordinary']['compare'][a]['pct']>=3.0 for a in comp),
  'ordinary_both':all(s[k]['compare']['old']['pct']>=0 and min(s[k]['compare'][a]['pct'] for a in comp)>=-2.0 for k in ('A','B')),
  'drop_one':all(s['ordinary']['compare'][a]['drop_max_gain']>0 for a in ['old',*comp]),
  'median_and_wins':all(s['ordinary']['compare'][a]['median_ratio']>=1 and s['ordinary']['compare'][a]['wtl'][0]>=s['ordinary']['compare'][a]['wtl'][2] for a in ['old',*comp]),
  'stress_robust':s['E']['compare']['old']['pct']>=0 and s['E']['compare']['old']['drop_max_gain']>=0
          and all(s[k]['compare']['old']['pct']>=-3.0 for k in ('large-open','large-dense')),
  'stress_strong_nonnegative':all(s['E']['compare'][a]['pct']>=0 for a in comp),
  'single_large_loss_zero':not any(s['all']['compare'][a]['bad_tails'] for a in ['old',*comp]),
  'clock':all(x<1.85 for x in s['all']['max_wall'].values()),
}
assert set(checks)==set(expected)
checks['pass_gate']=all(checks.values())
report['checks']=checks
report['freeze_sha256']=hashlib.sha256((root/'FREEZE.json').read_bytes()).hexdigest()
print(json.dumps(report,indent=2))
