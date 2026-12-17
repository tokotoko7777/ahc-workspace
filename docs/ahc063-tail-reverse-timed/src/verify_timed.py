from pathlib import Path
from collections import Counter, defaultdict
from judge import replay
import csv,hashlib,subprocess,re,sys
here=Path('run')
vis=Path(sys.argv[1] if len(sys.argv)>1 else 'official/unpacked/tools/target/release/vis').resolve()
d=here/'timed20'
rows=list(csv.DictReader(Path('results/timed20.tsv').open(),delimiter='\t'));assert len(rows)==60
costs=Counter();groups=defaultdict(dict)
for r in rows:
 case,cohort,arm=(r[k] for k in ('case','cohort','arm'))
 f=here/cohort/'in'/(case+'.txt')
 m=next(x for x in csv.DictReader((here/cohort/'meta.csv').open()) if x['file']==case)
 inp=f.read_bytes();assert m['seed']==r['seed'] and hashlib.sha256(inp).hexdigest()==m['input_sha256']
 dst=d/f'{cohort}.{case}.{arm}.out'
 b=dst.read_bytes();assert hashlib.sha256(b).hexdigest()==r['sha256']
 ck=replay(inp,b)
 for k,v in ck.items():assert int(r[k])==v,(case,arm,k,v)
 z=subprocess.run([vis,f.resolve(),dst.resolve()],cwd=d,capture_output=True,check=True)
 q=re.fullmatch(rb'Score = (\d+)\s*',z.stdout);assert q and int(q[1])==ck['cost'],(case,arm)
 costs[arm]+=ck['cost']
 groups[cohort,case][arm]=ck['cost']
assert costs=={'old':5467633,'shadow':5487584,'long_neck':5457605}
for a in ('old','shadow'):
 ds=[c['long_neck']-c[a] for c in groups.values()]
 print(a,len(ds),sum(x<0 for x in ds),sum(x==0 for x in ds),sum(x>0 for x in ds),sum(ds),'minus-largest',sum(ds)-min(ds))
print('verified',len(rows),dict(costs),'max-wall',max(float(r['seconds']) for r in rows))
