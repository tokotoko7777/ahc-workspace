import argparse,csv,collections,json,math
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('score',type=Path);p.add_argument('--out',type=Path)
a=p.parse_args();rows=list(csv.DictReader(a.score.open(),delimiter='\t'))
assert len(rows)==48
arms=['strong','skip','weighted-shadow','weighted'];by=collections.defaultdict(dict)
for r in rows:
 k=(r['cohort'],r['case'],r['seed']);assert r['arm'] not in by[k];by[k][r['arm']]=r
assert len(by)==12 and all(set(x)==set(arms) for x in by.values())
def total(b,arm):
 t=[x[arm] for x in b]
 return dict(score=sum(int(x['score']) for x in t),dig=sum(int(x['drill']) for x in t),survey=sum(int(x['survey']) for x in t),
  survey_cost=sum(float(x['survey_cost']) for x in t),wrong=sum(int(x['wrong_cost']) for x in t),
  max_wall=max(float(x['wall']) for x in t),wall_sum=sum(float(x['wall']) for x in t),cpu_sum=sum(float(x['cpu']) for x in t),
  cert_calls=sum(int(x['cert_calls']) for x in t),proved=sum(int(x['cert_ignored']) for x in t),
  fit=sum(int(x['fit']) for x in t),changes=sum(int(x['changed']) for x in t))
bands={'all':list(by.values()),'natural':[x for k,x in by.items() if 'natural' in k[0]],
       'stress':[x for k,x in by.items() if 'natural' not in k[0]]}
summary={k:{arm:total(v,arm) for arm in arms} for k,v in bands.items()}
def remove(r):return math.floor(1e6*max(1/int(r['N']),int(r['drill'])+float(r['survey_cost']))+.5)
cmp={}
for y in ('strong','skip','weighted-shadow'):
 d=[(int(v[y]['score'])-int(v['weighted']['score']),k,int(v[y]['score'])) for k,v in by.items()]
 d0=[remove(v[y])-remove(v['weighted']) for v in by.values()]
 hi=max(d)[0]
 cmp[y]=dict(gain=sum(t for t,k,s in d),sum_excluding_best=sum(t for t,k,s in d)-max(0,hi),
   no_wrong_gain=sum(d0),best_gain=hi,best_case=max(d)[1],
   wins=sum(t>0 for t,k,s in d),ties=sum(t==0 for t,k,s in d),losses=sum(t<0 for t,k,s in d),
   max_regression=max(-t/s for t,k,s in d), identical_actions=sum(x[y]['action_sha256']==x['weighted']['action_sha256'] for x in by.values()))
gate={
 'independent_and_time':all(int(x['score'])<10**9 and float(x['wall'])<3 for x in rows),
 'beats_strong_skip_shadow':all(x['gain']>0 for x in cmp.values()),
 'largest_improvement_removed':all(x['sum_excluding_best']>0 for x in cmp.values()),
 'ignoring_wrong_guess_fees':all(x['no_wrong_gain']>0 for x in cmp.values()),
 'natural_and_stress_not_worse':all(summary[g]['weighted']['score']<=summary[g]['skip']['score'] for g in ('natural','stress')),
 'max_regression_15p':all(x['max_regression']<=.15 for x in cmp.values()),
 'declared_changes_two_cases':sum(int(x['weighted']['changed'])>0 and x['weighted']['action_sha256']!=x['weighted-shadow']['action_sha256'] for x in by.values())>=2,
}
only=[(int(x['skip']['score'])-int(x['strong']['score']),float(x['skip']['wall'])-float(x['strong']['wall']),x['skip']['action_sha256']==x['strong']['action_sha256']) for x in by.values()]
speed=dict(score_delta=sum(r[0] for r in only),elapsed_delta=sum(r[1] for r in only),
 faster_cases=sum(r[1]<0 for r in only),same_actions=sum(r[2] for r in only))
o=dict(bands=summary,weighted=cmp,proof_only=speed,gate=gate,passed=all(gate.values()))
if a.out:a.out.write_text(json.dumps(o,indent=2)+'\n')
for g,zz in summary.items():
 print(g)
 for k,x in zz.items():print(k,x['score'],x['dig'],x['survey'],round(x['survey_cost'],6),x['wrong'],round(x['max_wall'],6),round(x['cpu_sum'],6),x['proved'],x['fit'],x['changes'],sep='\t')
print('proof_only',json.dumps(speed))
print('weighted',json.dumps(cmp))
print('gate',json.dumps(gate),'pass',o['passed'])
