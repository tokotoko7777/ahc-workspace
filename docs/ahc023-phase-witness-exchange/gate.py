
from pathlib import Path
import csv,json,sys
p=Path(sys.argv[1]); keys=['holdout','stress']
required={'old','speed','hot','extra','candidate'}
def read(k):
 m=json.loads((p/(k+'.manifest.json')).read_text())
 q={h['file']:h['input_sha'] for h in m}
 out={}
 for x in csv.DictReader((p/(k+'.csv')).open()):
  assert q[x['file']]==x['input_sha']
  r=out.setdefault(x['file'],{})
  assert x['arm'] not in r
  r[x['arm']]=x
 assert set(out)==set(q) and all(set(x)==required for x in out.values())
 return out
def summarize(raw,arm):
 a=[int(x[arm]['score']) for x in raw.values()];b=[int(x['candidate']['score']) for x in raw.values()]
 dif=[j-i for i,j in zip(a,b,strict=True)];w=sum(z>0 for z in dif)
 return dict(n=len(a),old=sum(a),candidate=sum(b),delta=sum(dif),without_largest=sum(dif)-max(0,max(dif)),wtl=[w,dif.count(0),sum(z<0 for z in dif)],
             worst=min(dif),worst_pct=min(100*(y-x)/x for x,y in zip(a,b,strict=True)),
             max_wall=max(float(v['candidate']['wall_s']) for v in raw.values()))
result={}
for k in keys:
 v=read(k)
 result[k]={c:summarize(v,c) for c in ['old','speed','hot','extra']}
 result[k]['waterway']={str(d):{c:summarize({j:x for j,x in v.items() if int(x["candidate"]["d"])==d},c) for c in ['old','speed','hot','extra']}
                       for d in range(1,5)}
 assert len(v)==(64 if k=='holdout' else 32)
# “Strong equal-time” is not cherry-picked after the test: every equal-time
# reference must pass. Extra-time is explicitly a secondary sensitivity.
wins=min(sum(result[k][c]['wtl'][0] for k in keys) for c in ('old','speed','hot'))
passed=wins>48 and all(
 result[k][c]['delta']>0 and result[k][c]['without_largest']>0 and result[k][c]['max_wall']<1.87
 for k in keys for c in ('old','speed','hot'))
print(json.dumps(dict(passed=passed,minimum_wins_vs_equal= wins,groups=result),indent=2))
