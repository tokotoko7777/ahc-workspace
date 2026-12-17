from pathlib import Path
import csv,hashlib,re,subprocess,collections,sys
from replay_bits import replay_bits
vis=Path(sys.argv[1] if len(sys.argv)>1 else 'official/tools/target/release/vis').resolve()
P=Path('run')
out=P/'timed18'
rows=list(csv.DictReader(Path('results/timed18.tsv').open(),delimiter='\t'));assert len(rows)==54
totals=collections.Counter()
for r in rows:
 c,k,arm=(r[x] for x in ('cohort','case','arm'))
 i=P/c/'in'/(k+'.txt');data=i.read_bytes()
 m=next(x for x in csv.DictReader((P/c/'meta.csv').open()) if x['file']==k)
 assert hashlib.sha256(data).hexdigest()==m['sha256'] and r['seed']==m['seed']
 dst=out/f'{c}.{k}.{arm}.out';b=dst.read_bytes()
 assert r['sha256']==hashlib.sha256(b).hexdigest()
 legal=replay_bits(data,b)
 z=subprocess.run([vis,i.resolve(),dst.resolve()],cwd=out,capture_output=True,check=True)
 q=re.fullmatch(rb'Score = (\d+)\s*',z.stdout)
 assert q and legal[0]==int(q[1])
 assert legal[:3]==tuple(map(int,(r['cost'],r['pours'],r['ops'])))
 totals[arm]+=legal[0]
 if arm=='shadow':assert b==(out/f'{c}.{k}.old.out').read_bytes()
assert totals=={'old':2969338,'shadow':2969338,'residue':2924141}
print('verified',len(rows),dict(totals))
