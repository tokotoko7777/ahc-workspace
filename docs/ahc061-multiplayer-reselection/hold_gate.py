#!/usr/bin/env python3
"""Evaluate only a pre-frozen candidate. All tests must pass prior to a formal run."""
import csv,sys,statistics as st,json,math,hashlib
from pathlib import Path
root=Path(sys.argv[1])
out=Path(sys.argv[2])
arms=('old','adapt','strong','shadow','more','candidate')
source=Path(sys.argv[3])
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
config=json.loads(source.read_text())
assert config['arms']==list(arms)
base=Path(__file__).resolve().parent
for name,digest in config['inputs'].items():assert digest==sha(base/name),name
excluded=set((base/'excluded.txt').read_text().split())|set((base/'development.txt').read_text().split())
rows={}
for split in ('natural','stress'):
    d={}
    seen=set()
    src=root/'inputs'/split/'meta.csv'
    inputs=list(csv.DictReader(src.open()))
    assert len(inputs)==config['sizes'][split]
    assert all(y['seed'] not in excluded for y in inputs)
    if split=='stress':assert {(int(y['M']),int(y['U'])) for y in inputs}=={(m,u) for m in range(2,9) for u in (1,3,5)}
    for f in sorted((root/'runs').glob(split+'-*'+'/cases.csv')):
        meta=json.loads(f.with_name('meta.json').read_text())
        assert meta['locked'] and meta['tester']==config['tester'] and meta['arms']==config['binaries']
        assert meta['inputs']==sha(src)
        assert meta['runner']==config['inputs']['bench.py'] and meta['replay']==config['inputs']['replay.py']
        assert len(meta['cpu'])==1 and not meta['mp']
        for r in csv.DictReader(f.open()):
            i=int(r['file'])
            seed=r['seed']
            assert all(r[k]==inputs[i][k] for k in ['seed','M','U','file'])
            assert r['rep']=='0' and (seed,r['arm']) not in seen
            assert int(r['score'])>0 and 0<float(r['wall'])<2.
            assert len(r['moves'])==64
            if r['arm'] in ('strong','shadow','more','candidate'):assert len(r['telemetry'].split())==5
            seen.add((seed,r['arm']))
            d.setdefault(seed,{})[r['arm']]=r
    assert len(d)==len(inputs) and all(set(v)==set(arms) for v in d.values())
    for v in d.values():assert sorted(int(x['order']) for x in v.values())==list(range(len(arms)))
    rows[split]=d
assert not set(rows['natural'])&set(rows['stress'])
rows['pooled']={**rows['natural'],**rows['stress']}
def group(table,m1,m2):
    pack=[z for z in table.values() if m1<=int(z['old']['M'])<=m2]
    if not pack:return {'n':0}
    scores={k:[int(z[k]['score']) for z in pack] for k in arms}
    def compare(k):
        p=scores['candidate'];q=scores[k]
        diff=[a-b for a,b in zip(p,q)]
        return dict(gain=sum(p)/sum(q)-1,w=sum(x>0 for x in diff),t=sum(x==0 for x in diff),
            l=sum(x<0 for x in diff),diff_without_best=sum(diff)-max(diff),
            best=max(diff),worst=min(diff),logmean=math.exp(st.mean(math.log(a/b) for a,b in zip(p,q)))-1,
            product_better=(math.prod(p)>math.prod(q)),trace_equal=sum(z[k]['moves']==z['candidate']['moves'] for z in pack))
    return dict(n=len(pack),score={k:sum(a) for k,a in scores.items()},
        wall={k:max(float(z[k]['wall']) for z in pack) for k in arms},
        compare={k:compare(k) for k in arms[:-1]})
stats={k:{label:group(v,*m) for label,m in [('all',(2,8)),('multi',(3,8)),('two',(2,2)),('small',(3,4)),('large',(5,8))]} for k,v in rows.items()}
pooled=stats['pooled']
multi=pooled['multi']['compare']
def pass_percent(group,k,delta):
    return group['score']['candidate']*100>=group['score'][k]*(100+delta)
checks={
 'wall':max(pooled['all']['wall'].values())<1.70,
 'two_equal':pooled['two']['compare']['old']['trace_equal']==pooled['two']['n'],
 'gain':all(pass_percent(pooled['multi'],k,lim) for k,lim in [('old',2),('adapt',0),('strong',1),('shadow',1),('more',0)]),
 'robust':all(multi[k]['w']>multi[k]['l'] and multi[k]['diff_without_best']>0 and multi[k]['product_better'] for k in ('old','strong','shadow')),
 'split':all(pass_percent(stats[x]['multi'],k,0) for x in ('natural','stress') for k in ('old','strong','shadow')),
 'layers':all(pass_percent(pooled[x],k,-3) for x in ('small','large') for k in ('old','strong','shadow'))
}
result=dict(stats=stats,checks=checks,passed=all(checks.values()))
content=json.dumps(result,indent=2)+'\n'
if '--audit' in sys.argv:assert content==out.read_text()
else:out.write_text(content)
print(json.dumps({'checks':checks,'passed':result['passed'],'mp':multi},indent=2))
