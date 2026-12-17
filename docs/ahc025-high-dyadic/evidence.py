from pathlib import Path
import csv,hashlib,json,math,statistics,gzip
from run import check,sha
from compare import data
def eligible(x):
 n,d,q=map(int,(x['N'],x['D'],x['Q']))
 return q>=10*n and d>=3
def summary(pairs):
 assert pairs
 old,new=zip(*pairs)
 a=[int(x['score']) for x in old];b=[int(x['score']) for x in new]
 delta=[v-u for u,v in zip(a,b)]
 log=[math.log(v/u) for u,v in zip(a,b)]
 return dict(n=len(pairs),base=sum(a),candidate=sum(b),delta=sum(delta),trim=sum(delta)-min(0,min(delta)),
             absolute_ratio=sum(b)/sum(a),geo=math.exp(statistics.mean(log)),
             win=sum(x<0 for x in delta),tie=delta.count(0),loss=sum(x>0 for x in delta),
             best=min(delta),worst=max(delta),maxwall=max(float(x['wall'])for x in (*old,*new)),
             wall_old=sum(float(x['wall'])for x in old),wall_new=sum(float(x['wall'])for x in new),
             cpu_old=sum(float(x['cpu'])for x in old),cpu_new=sum(float(x['cpu'])for x in new),
             same=sum(x['output_sha']==y['output_sha']for x,y in pairs))
def passed(z):
 return z['delta']<0 and z['trim']<0 and z['geo']<1. and z['win']>z['loss'] and z['maxwall']<1.85
def audit(tag,cohort,expected,arms,reg=Path('dev'),proof=True):
 rows=list(csv.DictReader((Path('results')/(tag+'.csv')).open()))
 m=list(csv.DictReader((reg/cohort/'manifest.csv').open()))
 assert len(m)==expected and len(rows)==expected*len(arms)
 for i,row in enumerate(rows):
  j,k=divmod(i,len(arms));spec=m[j]
  assert row['arm']==arms[(j+k)%len(arms)] and int(row['order'])==k
  assert all(row[key]==v for key,v in spec.items())
  if not proof:continue
  src=(reg/cohort/(spec['file']+'.txt')).read_bytes();assert sha(src)==row['input_sha256']
  d=Path('out')/tag/row['arm']
  get=lambda f:gzip.decompress((d/f"0-{spec['file']}.{f}.gz").read_bytes())
  ok=check(src,get('txt'),get('log'))
  assert all(str(value)==row[field]for field,value in ok.items())
 return data([tag])
def paired(d,ref,arm,active=eligible):
 assert set(d[ref])==set(d[arm])
 return [(r,d[arm][k]) for k,r in d[ref].items()if active(r)]
def validate(frozen):
 assert frozen['complete'] and all(sha(Path(k).read_bytes())==v for k,v in frozen['files'].items())
def check_partition():
 seen=set(map(int,Path('exclusions.txt').read_bytes().split()));h=set();n=0
 for p in Path('dev').glob('*/manifest.csv'):
  for x in csv.DictReader(p.open()):
   assert int(x['seed'])not in seen and x['input_sha256']not in h
   seen.add(int(x['seed']));h.add(x['input_sha256']);n+=1
 return n
