"""Descriptive development-only paired audit. No candidate is adopted here."""
from pathlib import Path
import hashlib,csv,json,random,statistics as st,sys
from collections import defaultdict
base=Path(sys.argv[1])
d=Path(sys.argv[2])
used=set((base/'excluded.txt').read_text().split())|set((base/'development.txt').read_text().split())
for split in ['natural','stress']:used|={x['seed'] for x in csv.DictReader((base/'seeds'/(split+'.csv')).open())}
assert len(used)==3771
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
orig=list(csv.DictReader((d/'inputs/confirm/meta.csv').open()))
inputs=list(csv.DictReader((d/'inputs/active/meta.csv').open()))
assert len(orig)==48==len({r['seed'] for r in orig}) and not used&{r['seed'] for r in orig}
assert [r for r in orig if int(r['M'])>2 and int(r['U'])>1]==inputs
arms='old adapt strong more shadow exact attack any home return'.split()
rows=defaultdict(dict);ref=None
for f in sorted((d/'runs').glob('batch-*/cases.csv')):
    data=json.loads(f.with_name('meta.json').read_text())
    assert data['locked'] and len(data['cpu'])==1
    assert data['runner']==sha(base/'bench.py') and data['replay']==sha(base/'replay.py')
    assert data['inputs']==sha(d/'inputs/active/meta.csv')
    if not ref:ref=data
    else:assert data==ref
    for r in csv.DictReader(f.open()):
        name=r['file'];key=r['arm']
        assert key not in rows[name] and int(r['rep'])==0 and 0<float(r['wall'])<2
        assert int(r['score'])>0 and len(r['moves'])==64
        rows[name][key]=r
assert len(rows)==len(inputs)
for i,meta in enumerate(inputs):
    items=rows[meta['file']]
    assert set(items)==set(arms)
    shift=i//2%len(arms)
    order=arms[shift:]+arms[:shift]
    if i%2:order.reverse()
    assert sorted(arms,key=lambda k:int(items[k]['order']))==order
    assert all(z[k]==meta[k] for z in items.values() for k in ('M','U','seed'))
def measures(group):
    out={}
    for k in arms:
        vals=[r[k] for r in group]
        dur=[float(x['wall']) for x in vals]
        out[k]=dict(total=sum(int(x['score']) for x in vals),
          max_wall=max(dur),median=st.median(dur),
          visits=sum(int(x['telemetry'].split()[0]) for x in vals) if vals[0]['telemetry'] else None,
          cut=sum(int(x['telemetry'].split()[3]) for x in vals) if vals[0]['telemetry'] else None)
    return out
def compare(group,a,b,boot=False):
    y=[(int(r[a]['score']),int(r[b]['score'])) for r in group]
    d=[p-q for p,q in y];m=group[d.index(min(d))]
    proposed=dict(gain=sum(d)/sum(q for p,q in y),delta=sum(d),
        wtl=[sum(z>0 for z in d),d.count(0),sum(z<0 for z in d)],
        without_best=sum(d)-max(d),geomean=st.geometric_mean(p/q for p,q in y)-1,
        worst=[m[a]['file'],m[a]['M'],m[a]['U'],min(d)],same=sum(r[a]['moves']==r[b]['moves'] for r in group))
    if boot:
        rng=random.Random(61129);sample=[]
        for _ in range(5000):
            t=rng.choices(y,k=len(y))
            sample.append(sum(v[0] for v in t)/sum(v[1] for v in t)-1)
        q=st.quantiles(sample,n=40,method='inclusive')
        proposed['resample_range']=[q[0],q[-1]]
    return proposed
def build(group,b):
    pairs={('exact',k) for k in arms if k!='exact'}|{(k,'strong') for k in arms if k!='strong'}|{('any','shadow'),('any','attack'),('any','home')}
    return {'n':len(group),'arms':measures(group),'pairs':{a+'-'+k:compare(group,a,k,b) for a,k in sorted(pairs)}}
groups={'all':(3,8),'small':(3,4),'large':(5,8)}
result={name:build([x for k,x in sorted(rows.items()) if lo<=int(x['old']['M'])<=hi],name=='all') for name,(lo,hi) in groups.items()}
print(json.dumps(result,indent=2))
