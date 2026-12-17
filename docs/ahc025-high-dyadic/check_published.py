"""Offline integrity audit for the tracked evidence; this does NOT rerun the solver."""
import csv,hashlib,json,sys,math,statistics
from pathlib import Path
def sha(payload):return hashlib.sha256(payload).hexdigest()
def read(fn):return json.loads(Path(fn).read_bytes())
def rows(raw):return list(csv.DictReader(raw.decode().splitlines()))
def fact(key):
 p=Path('evidence',key+'.csv')
 if p.exists():return p.read_bytes()
 blocks=sorted(p.parent.glob(key+'.part*.csv'));assert len(blocks)>1
 body=b'';original=None
 for i,f in enumerate(blocks):
  assert f.stem==f'{key}.part{i:02}'
  hdr,rest=f.read_bytes().split(b'\n',1)
  if original is None:original=hdr;body=hdr+b'\n'
  assert original==hdr and rest.endswith(b'\n')
  body+=rest
 return body
def scope(x):return int(x['Q'])>=10*int(x['N'])and int(x['D'])>=3
def verify_pair(x,y,p):
 a=[int(x[k]['score'])for k in x];b=[int(y[k]['score'])for k in x]
 diff=[j-i for i,j in zip(a,b,strict=True)]
 assert len(diff)==p['n'] and sum(a)==p['base'] and sum(b)==p['candidate']
 assert sum(diff)==p['delta'] and sum(diff)-min(0,min(diff))==p['trim']
 assert min(diff)==p['best'] and max(diff)==p['worst']
 assert sum(i<0 for i in diff)==p['win']and sum(i>0 for i in diff)==p['loss']and diff.count(0)==p['tie']
 assert sum(x[k]['output_sha']==y[k]['output_sha']for k in x)==p['same']
 assert abs(math.exp(statistics.mean([math.log(v/u)for u,v in zip(a,b,strict=True)]))-p['geo'])<1.e-10
 assert max(float(z['wall'])for z in [*x.values(),*y.values()])<1.85
 assert len(x)==len(y)
assert __debug__,'Use an ordinary Python interpreter without -O'
count=0
for line in Path('FILES.sha256').read_text().splitlines():
 h,name=line.split('  ',1)
 assert not Path(name).is_absolute() and '..' not in Path(name).parts
 assert sha(Path(name).read_bytes())==h,name
 count+=1
f=read('FREEZE.json');g=read('gate.json')if Path('gate.json').is_file()else None
assert f['complete']and f['frozen']
if g:assert f['source_sha256']==g['source_sha256']
if g:assert f['binary_sha256']==g['binary_sha256'] and sha(Path('FREEZE.json').read_bytes())==g['freeze_sha256']
assert f['files']['solver.cpp']==sha(Path('solver.cpp').read_bytes())==f['source_sha256']
exraw=b''.join(x.read_bytes()for x in sorted(Path('.').glob('exclusions.??.txt')))
ex=set(exraw.decode().split());seen={};hset=set()
for tab in sorted(Path('evidence/manifest').glob('*.csv')):
 for z in rows(tab.read_bytes()):
  k=z['seed'];h=z['input_sha256']
  assert k not in ex and k not in seen and h not in hset
  seen[k]=z;hset.add(h)
assert len(seen)==(192 if g is None else 528)
if g:assert len(seen)==g['distinct_cases']
def table(tag,expected):
 payload=fact(tag)
 assert sha(payload)==expected,tag
 t=rows(payload)
 if tag=='probe-post':return t
 for r in t:
  assert all(r[k]==v for k,v in seen[r['seed']].items())
 return t
work=0;dev={}
for name,h in f['files'].items():
 if name.startswith('results/'):
  if name.endswith('.csv'):
   table_name=Path(name).stem
   t=table(table_name,h);work+=len(t)
   dev[table_name]={}
   for r in t:
    assert scope(r) and float(r['wall'])<1.85
    p=dev[table_name].setdefault(r['arm'],{})
    assert r['seed']not in p;p[r['seed']]=r
  else:assert sha(Path('evidence',Path(name).name).read_bytes())==h
 elif name=='exclusions.txt':assert sha(exraw)==h
 elif name.startswith('dev/'):assert sha(Path('evidence/manifest',name.split('/')[1]+'.csv').read_bytes())==h
 elif not name.startswith(('build/','tools/')):assert sha(Path(name).read_bytes())==h,name
assert work==5280
for panel,q in f['dev'].items():
 c=dev[panel+'-static']['solver']
 src=dev[panel+'-mix'][f['named_arm']]
 assert len(c)==len(src)and all(c[k]['output_sha']==src[k]['output_sha']for k in src)
 verify_pair(dev[panel+'-mix']['solver'],c,q['base'])
 verify_pair(dev[panel+'-controls'][f['named_control']],c,q['oldwork'])
 for name in ('mix','controls'):
  for arm,z in f['diagnostic'][panel][name].items():verify_pair(dev[panel+'-mix']['solver'],dev[panel+'-'+name][arm],z)
if not g:
 print('OK prehold:',count,'digests;',work,'development dialogues')
 sys.exit(0)
arms=['base',f['control'],f['arm']];acc={k:{}for k in arms};guard={k:{}for k in arms};hold=0
for tag,h in g['results_sha256'].items():
 t=table(tag,h);hold+=len(t);target={k:{}for k in arms}
 for i,r in enumerate(t):
  j,p=divmod(i,3);k=r['arm']
  assert p==int(r['order']) and k==arms[(j+p)%3]
  assert float(r['wall'])<1.85
  if scope(r):
   target[k][r['seed']]=r
   if tag.startswith('hold-'):acc[k][r['seed']]=r
  else:guard[k][r['seed']]=r
 for ref in arms[:2]:
  z=g['panels'][tag][ref]
  if z:verify_pair(target[ref],target['solver'],z)
  if g['eligible']and tag.startswith('hold-'):assert z['delta']<0 and z['trim']<0
  if g['eligible']and tag=='stress'and ref=='base':assert z['candidate']<=1.05*z['base']
assert hold==1008
for ref,z in g['aggregate'].items():
 verify_pair(acc[ref],acc['solver'],z)
 if g['eligible']:assert z['delta']<0 and z['trim']<0 and z['win']>z['loss']and z['geo']<1
verify_pair(guard['base'],guard['solver'],g['protected'])
if g['eligible']:assert g['protected']['same']==g['protected']['n']
print(f'OK: {count} digests; {len(seen)} new inputs; {work} development and {hold} holdout records')
if not Path('formal/paired.json').exists():sys.exit(0)
ps=read('formal/paired.json');g0=read('formal/ranked/summary.json')
assert ps['source_sha256']==f['source_sha256'] and ps['rank']==read('formal/independent.json')
original=[];n=g0['historical_entrants']+1
assert n==1086
for name,h in ps['tables_sha256'].items():
 data=Path(name).read_bytes();assert sha(data)==h
 original+=rows(data)
assert len(original)==5000 and [r['file']for r in original]==[f'{i:04}'for i in range(5000)]
assert len({r['seed']for r in original})==len({r['input_sha256']for r in original})==5000
assert all(r['seed']in ex and r['seed']not in seen and r['input_sha256']not in hset for r in original)
assert sum(int(r['archived_points'])for r in original)==492832027444
for k,m in ps['rank'].items():
 own=lead=0
 for r in original:
  b,t=(int(r[k+'_'+j])for j in ('better','ties'))
  point=(10**8*(2*n-2*b-t)+n)//(2*n)
  assert point==int(r[k+'_added']);own+=point
  lead+=int(r[k+'_winner_added'])
 assert (own,lead,lead-own)==(m['own'],m['winner'],m['gap'])
 assert m['rank']==g0['arms'][k]['added_rank']
 assert sum(int(r[k+'_score'])for r in original)==g0['arms'][k]['absolute']
 assert max(float(r[k+'_seconds'])for r in original)<1.85
outside=[r['file']for r in original if not scope(r)and r['incumbent_output_sha256']!=r['candidate_output_sha256']]
assert outside==g0['scope_audit']['outside_changes']
print(f'OK: {len(original)} paired rows; {len(outside)} out-of-scope differences. Rechecking the actual ranks needs the public matrix.')
