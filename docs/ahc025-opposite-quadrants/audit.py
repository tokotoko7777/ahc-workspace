"""CPU sum by replicate, input-paired bootstrap with repeated measurements held together."""
import gzip,json,csv,math,random,statistics
from pathlib import Path
from run import check,sha
def verify(tag):
 records=list(csv.DictReader(Path('results',tag+'.csv').open()))
 inputs=list(csv.DictReader(Path('dev',tag,'manifest.csv').open()))
 arms=('base','pair','risk','speed')
 n=len(inputs);assert n==32 and len(records)==2*n*len(arms)
 d={a:[[],[]]for a in arms}
 for i,r in enumerate(records):
  p,t=divmod(i,len(arms));rep,j=divmod(p,n)
  assert int(r['rep'])==rep and int(r['order'])==t
  assert r['arm']==arms[(rep+j+t)%len(arms)]
  x=inputs[j];assert all(r[k]==v for k,v in x.items())
  b=Path('dev',tag,r['file']+'.txt').read_bytes();assert sha(b)==r['input_sha256']
  f=Path('out',tag,r['arm'])
  def raw(ext):return gzip.decompress((f/(str(rep)+'-'+r['file']+'.'+ext+'.gz')).read_bytes())
  z=check(b,raw('txt'),raw('log'));assert all(str(v)==r[k]for k,v in z.items())
  d[r['arm']][rep].append(r)
 print('PASS raw',len(records))
 out={}
 for a in arms:
  pair=[]
  def total(role,j,k):return sum(float(x[k]) for x in d[role][j])
  def total2(role,k):return [total(role,j,k)for j in [0,1]]
  def any_change(x,y):
   if x['output_sha']==y['output_sha']:assert x['score']==y['score'] and x['answer_sha']==y['answer_sha'];return False
   assert max(float(x['wall']),float(y['wall']))>=1.31,(x,y)
   return True
  bad=[]
  for i,x in enumerate(inputs):
   inc=[d['base'][j][i]for j in range(2)]
   tr=[d[a][j][i]for j in range(2)]
   if any(any_change(inc[0],r) for r in inc+tr):
    bad.append(x['file']);continue
   pair.append(tuple(sum(float(r['cpu'])for r in zz)for zz in (inc,tr)))
  rng=random.Random(80399225)
  def ratio(data):
   x,y=zip(*data);return sum(y)/sum(x)
  boot=sorted(ratio(rng.choices(pair,k=len(pair)))for _ in range(2000))
  s=dict(cpu=total2(a,'cpu'),wall=total2(a,'wall'),score=[int(x)for x in total2(a,'score')],
         max_seconds=max(float(x['wall'])for j in range(2)for x in d[a][j]),
         n_same=len(pair),changed_at_clock=bad,paired_cpu_ratio=ratio(pair),
         bootstrap95=[boot[49],boot[1949]],median_case=statistics.median(y/x for x,y in pair))
  out[a]=s;print(a,s)
 Path('checks/metrics.json').write_text(json.dumps(out,indent=2)+'\n')
verify('speed-A')
