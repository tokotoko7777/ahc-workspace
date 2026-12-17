from pathlib import Path
from collections import Counter
from judge import replay
import csv,hashlib,subprocess,re,sys
here=Path('run')
vis=Path(sys.argv[1] if len(sys.argv)>1 else 'official/unpacked/tools/target/release/vis').resolve()
for tag in ('pocket20','pocket_controls20'):
 d=here/tag
 rows=list(csv.DictReader(Path('results',tag+'.tsv').open(),delimiter='\t'));assert len(rows)==60
 costs=Counter()
 for r in rows:
  case,cohort,arm=(r[k] for k in ('case','cohort','arm'))
  f=here/cohort/'in'/(case+'.txt')
  m=next(x for x in csv.DictReader((here/cohort/'meta.csv').open()) if x['file']==case)
  inp=f.read_bytes();assert m['seed']==r['seed'] and hashlib.sha256(inp).hexdigest()==m['input_sha256']
  dst=d/f'{cohort}.{case}.{arm}.out'
  b=dst.read_bytes();assert hashlib.sha256(b).hexdigest()==r['sha256']
  ck=replay(inp,b)
  for k,v in ck.items():assert int(r[k])==v,(case,arm,k,v)
  prior=replay(inp,(here/f'timed20/{cohort}.{case}.old.out').read_bytes())
  assert all(int(r['old_'+k])==prior[k] for k in ('cost','turn','error','missing'))
  z=subprocess.run([vis,f.resolve(),dst.resolve()],cwd=d,capture_output=True,check=True)
  q=re.fullmatch(rb'Score = (\d+)\s*',z.stdout);assert q and int(q[1])==ck['cost'],(case,arm)
  costs[arm]+=ck['cost']
 expected={'pocket20':{'plain':5377702,'oriented':5417687,'bridged':5407666},
           'pocket_controls20':{'cut_strong':5367716,'uncut_strong':5437633,'novel_bridge':5407711}}
 assert costs==expected[tag]
 print('verified',tag,len(rows),dict(costs))
