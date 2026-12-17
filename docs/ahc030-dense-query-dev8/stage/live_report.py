import argparse,csv,json,math
from collections import defaultdict,Counter
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument('score',type=Path);p.add_argument('--out',type=Path)
a=p.parse_args()
rows=list(csv.DictReader(a.score.open(),delimiter='\t'))
assert len(rows)==32
arms=['strong','shadow','dense','mitm']
by=defaultdict(dict)
for r in rows:
 k=(r['cohort'],r['case'],r['seed'])
 assert r['arm'] not in by[k];by[k][r['arm']]=r
assert len(by)==8 and all(set(v)==set(arms) for v in by.values())
def total(block,arm):
 return dict(score=sum(int(x[arm]['score']) for x in block),
   drills=sum(int(x[arm]['drill']) for x in block),
   surveys=sum(int(x[arm]['survey']) for x in block),
   survey_cost=sum(float(x[arm]['survey_cost']) for x in block),
   answers=sum(int(x[arm]['wrong'])+1 for x in block),
   wrong_cost=sum(int(x[arm]['wrong_cost']) for x in block),
   max_wall=max(float(x[arm]['wall']) for x in block),
   attempts=sum(int(x[arm]['attempts']) for x in block),
   fit=sum(int(x[arm]['fit']) for x in block),
   candidate_steps=sum(int(x[arm]['next_eval']) for x in block),
   changed_steps=sum(int(x[arm]['changed']) for x in block),
   arms_fit_cases=sum(int(x[arm]['fit'])>0 for x in block),
   arms_changed_cases=sum(int(x[arm]['changed'])>0 for x in block))
blocks={'all':list(by.values()),'natural':[x for k,x in by.items() if 'natural' in k[0]],
        'stress':[x for k,x in by.items() if 'natural' not in k[0]]}
summary={k:{arm:total(v,arm) for arm in arms} for k,v in blocks.items()}
versus={}
for arm in ('strong','shadow','mitm'):
 cross=list(by.values())
 raw=[(int(x['dense']['score']),int(x[arm]['score']),x[arm]['cohort'],x[arm]['case']) for x in cross]
 it=max(raw,key=lambda y:y[0]/y[1])
 versus[arm]=dict(win=sum(x<y for x,y,*_ in raw),tie=sum(x==y for x,y,*_ in raw),
  loss=sum(x>y for x,y,*_ in raw),worst=(it[0]/it[1]-1),worst_case=it[-2:],
  actions_same=sum(x[arm]['action_sha256']==x['dense']['action_sha256'] for x in cross))
gate={
 'action_replacements_two_cases':sum(int(x['dense']['changed'])>0 and x['dense']['action_sha256']!=x['shadow']['action_sha256'] for x in by.values())>=2,
 'all_valid_under_3s':all(float(r['wall'])<3 and int(r['score'])<10**9 for r in rows),
 'beats_strong_shadow_mitm':all(summary['all']['dense']['score']<summary['all'][arm]['score'] for arm in ('strong','shadow','mitm')),
 'natural_and_stress_not_worse':all(summary[k]['dense']['score']<=summary[k]['strong']['score'] for k in ('natural','stress')),
 'worst_regression_le_15_percent':all(versus[arm]['worst']<=.15+1e-12 for arm in ('strong','shadow','mitm')),
}
data={'summary':summary,'vs':versus,'gate':gate,'pass':all(gate.values())}
if a.out:a.out.write_text(json.dumps(data,ensure_ascii=False,indent=2)+'\n')
for k,v in summary.items():
 print(k)
 for n,x in v.items():
  print(n,x['score'],x['drills'],x['surveys'],round(x['survey_cost'],6),x['wrong_cost'],
     round(x['max_wall'],6),x['attempts'],x['fit'],x['candidate_steps'],x['changed_steps'],sep='\t')
print('vs',json.dumps(versus,ensure_ascii=False))
print('gate',json.dumps(gate,ensure_ascii=False),'pass',data['pass'])
