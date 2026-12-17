from pathlib import Path
import csv,hashlib,re,subprocess,collections,sys
from replay_bits import replay_bits
vis=Path(sys.argv[1] if len(sys.argv)>1 else 'official/tools/target/release/vis').resolve()
P=Path('run')
raw=P/'fixed24'
checked={}
for run,n in [('fixed24',48),('fast24',64),('bound24',48)]:
 rows=list(csv.DictReader(Path('results',run+'.tsv').open(),delimiter='\t'));assert len(rows)==n
 for r in rows:
  c,k,which=(r[x] for x in ('cohort','case','arm'))
  v='cost' if which in ('cost','fast','bound') else which
  i=P/c/'in'/(k+'.txt'); rawbytes=i.read_bytes()
  m=next(x for x in csv.DictReader((P/c/'meta.csv').open()) if x['file']==k)
  assert hashlib.sha256(rawbytes).hexdigest()==m['sha256'] and r['seed']==m['seed']
  b=raw/f'{c}.{k}.{v}.out'
  out=b.read_bytes();assert r['sha256']==hashlib.sha256(out).hexdigest(),(run,c,k,which)
  if b not in checked:
   legal=replay_bits(rawbytes,out)
   z=subprocess.run([vis,i.resolve(),b.resolve()],cwd=raw,capture_output=True,check=True)
   q=re.fullmatch(rb'Score = (\d+)\s*',z.stdout)
   assert q and legal[0]==int(q[1])
   checked[b]=legal[:3]
  assert checked[b]==tuple(map(int,(r['cost'],r['pours'],r['ops'])))
 print(run,n,'input and byte-matched, legal')
print('distinct output file verifications',len(checked))
