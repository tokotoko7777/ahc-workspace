from pathlib import Path
from collections import Counter
from judge import replay
import csv,hashlib,subprocess,re,sys
here=Path('run')
vis=Path(sys.argv[1] if len(sys.argv)>1 else 'official/unpacked/tools/target/release/vis').resolve()
for tag,count in {'fixed16':64,'refined16':96,'ablate16':112}.items():
 d=here/tag
 rows=list(csv.DictReader(Path('results',tag+'.tsv').open(),delimiter='\t'));assert len(rows)==count
 costs=Counter()
 for r in rows:
  case=r['case']; cohort=r['cohort'];arm=r['arm']
  f=here/cohort/'in'/(case+'.txt')
  m=next(x for x in csv.DictReader((here/cohort/'meta.csv').open()) if x['file']==case)
  inp=f.read_bytes();assert m['seed']==r['seed'] and hashlib.sha256(inp).hexdigest()==m['input_sha256']
  dst=d/f'{cohort}.{case}.{arm}.out'
  b=dst.read_bytes();assert hashlib.sha256(b).hexdigest()==r['sha256']
  ck=replay(inp,b)
  for k,v in ck.items():assert int(r[k])==v,(tag,case,arm,k,v)
  z=subprocess.run([vis,f.resolve(),dst.resolve()],cwd=d,capture_output=True,check=True)
  q=re.fullmatch(rb'Score = (\d+)\s*',z.stdout);assert q and int(q[1])==ck['cost'],(tag,case,arm)
  costs[arm]+=ck['cost']
 print(tag,count,dict(costs))
