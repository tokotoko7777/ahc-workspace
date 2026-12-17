"""Verify CSV alignment, hashes, repetitions and reported CPU ratios; no solver needed."""
import csv,json,math,statistics,hashlib,random
from pathlib import Path
sha=lambda b:hashlib.sha256(b).hexdigest()
def rows(p):return list(csv.DictReader(Path(p).open()))
for s in Path('FILES.sha256').read_text().splitlines():
 h,k=s.split('  ',1)
 assert h==sha(Path(k).read_bytes()),k
fixed=rows('checks/fixed.csv');active=rows('results/speed-A.csv')
assert len(fixed)==32 and len(active)==256
f=rows('dev/unit-control/manifest.csv');t=rows('dev/speed-A/manifest.csv')
assert len(f)==8 and len(t)==32 and len({x['seed']for x in f+t})==len({x['input_sha256']for x in f+t})==40
assert all(int(x['D'])>=3 and int(x['Q'])>=10*int(x['N'])for x in f+t)
arms=('base','pair','risk','speed')
for i,c in enumerate(f):
 batch=fixed[i*4:i*4+4];assert tuple(x['arm']for x in batch)==arms
 assert {x['input_sha256']for x in batch}=={c['input_sha256']}
 assert len({(x['score'],x['output_sha'],x['answer_sha'])for x in batch})==1
data={arm:[[],[]]for arm in arms}
for i,c in enumerate(active):
 j,k=divmod(i,4);r,n=divmod(j,32)
 assert c['arm']==arms[(n+r+k)%4]and int(c['order'])==k
 assert int(c['rep'])==r and all(c[k]==v for k,v in t[n].items())
 data[c['arm']][r].append(c)
m=json.loads(Path('checks/metrics.json').read_bytes())
for arm in arms:
 report=m[arm]
 base=data['base'];alt=data[arm]
 assert all(math.isclose(sum(float(x['cpu'])for x in alt[r]),report['cpu'][r])for r in range(2))
 assert all(sum(int(x['score'])for x in alt[r])==report['score'][r]for r in range(2))
 assert max(float(x['wall'])for r in alt for x in r)==report['max_seconds']<2.
 pairs=[];differ=[]
 for i,x in enumerate(t):
  seq=[r[i]for r in base+alt]
  if len({(r['output_sha'],r['answer_sha'],r['score'])for r in seq})>1:differ.append(x['file']);continue
  pairs.append((sum(float(r[i]['cpu'])for r in base),sum(float(r[i]['cpu'])for r in alt)))
 assert differ==report['changed_at_clock'] and len(pairs)==report['n_same']
 def ratio(p):
  x,y=zip(*p);return sum(y)/sum(x)
 rng=random.Random(80399225)
 a=sorted(ratio(rng.choices(pairs,k=len(pairs)))for _ in range(2000))
 assert [a[49],a[1949]]==report['bootstrap95']
 assert ratio(pairs)==report['paired_cpu_ratio']
print('PASS: 32 fixed and 256 timed rows')
