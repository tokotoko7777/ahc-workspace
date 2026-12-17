#!/usr/bin/env python3
"""Generate and preselect the wide K5 gate from seed and structural metadata alone."""
import csv,hashlib,json,subprocess,sys
from pathlib import Path

def sha(x):return hashlib.sha256(x).hexdigest()
root=Path('run')
stage=root/'k5-widegate-plan'
stage.mkdir(exist_ok=False)
seedpaths=[Path('official/formal-seeds.txt'),*sorted(Path('prior').glob('*-seeds.txt')),*sorted(Path('prior').glob('*-seeds.csv')),*sorted(root.glob('*/seeds.txt'))]
used=set(range(5000))
for f in seedpaths:
    if f.suffix=='.csv':
        used.update(int(r['seed']) for r in csv.DictReader(f.open()))
    else:used.update(map(int,f.read_text().split()))
(stage/'old-exclusion-seeds.txt').write_text(''.join(f'{x}\n' for x in sorted(used)))
(stage/'old-exclusion-sources.json').write_text(json.dumps({str(x):sha(x.read_bytes()) for x in seedpaths},indent=2)+'\n')
spec=[
 ('natural-long','natural-pool',128,24,5,None,None),
 ('boundary','boundary',12,12,5,14005,None),
 ('high-d','high-d-boundary',6,6,5,14005,10000),
 ('high-d','high-d-long',6,6,5,64000,10000),
 ('off-k4-active','off-k4-active',12,12,4,12004,None),
 ('off-k5','off-k5-edge',6,6,5,14004,None),
 ('off-k5','off-k5-short',6,6,5,4000,None),
 ('off-short','off-short-k4',6,6,4,4000,None),
 *[('off-short',f'off-short-k{k}',2,2,k,4000,None) for k in (6,8,20)],
 *[('off-legacy',f'off-legacy-k{k}-t{t}',1,1,k,t,None) for k in (8,12,16,20) for t in (16000,32000,64000)]
]
(stage/'generation-plan.json').write_text(json.dumps(spec,indent=2)+'\n')
pos=collections_pos={}
rows=[]
newpool=set()
for cat,key,n,count,k,t,d in spec:
    slug='k5-widegate-'+key;dest=root/slug
    args=['python3','stage/cases.py',str(dest),slug,'--count',str(n),'--K',str(k)]
    if t is not None:args.extend(('--T',str(t)))
    if d is not None:args.extend(('--D',str(d)))
    subprocess.run(args,check=True)
    seeds=list(map(int,(dest/'seeds.txt').read_text().split()))
    assert len(seeds)==len(set(seeds))==n and not (set(seeds)&(used|newpool))
    newpool.update(seeds)
    r=list(csv.DictReader((dest/'meta.csv').open()))
    assert [int(x['seed']) for x in r]==seeds
    if cat=='natural-long':r=[x for x in r if int(x['T'])>=14005]
    assert len(r)>=count
    for z in r[:count]:
        f=dest/'in'/(z['file']+'.txt')
        b=f.read_bytes()
        N,K,H,T,D=map(int,b.splitlines()[0].split())
        assert (N,K,H,T,D)==(20,k,1000,int(z['T']),int(z['D']))
        assert t is None or t==T
        assert d is None or d==D
        assert z['sha256']==sha(b)
        i=pos.get(cat,0);pos[cat]=i+1
        eligible=K==5 and T>=14005
        assert eligible!=cat.startswith('off-')
        if eligible:
            a='ABD'; h=i%3
            order=a[h:]+a[:h]
        else:
            a=['A1','D1','A2','D2']
            if (i//4)%2:a=list(reversed(a))
            h=i%4
            order=' '.join(a[h:]+a[:h])
        rows.append(dict(file=f'{cat}-{i:02}',seed=z['seed'],sha256=z['sha256'],K=K,T=T,D=D,cohort=cat,
                         input_path=str(f),source_position=z['file'],cohort_pos=i,eligible=int(eligible),
                         live_order=order,clock_replay=int(not eligible and i==0)))
assert pos=={'natural-long':24,'boundary':12,'high-d':12,'off-k4-active':12,'off-k5':12,'off-short':12,'off-legacy':12}
assert len(rows)==len({r['sha256'] for r in rows})==len({r['seed'] for r in rows})==96
assert len(newpool)==200
with (stage/'rows.csv').open('x') as f:
    w=csv.DictWriter(f,rows[0].keys());w.writeheader();w.writerows(rows)
(stage/'all-new-pool-seeds.txt').write_text(''.join(f'{n}\n' for n in sorted(newpool)))
print('old exclusion',len(used),'new pool',len(newpool),'selected',len(rows))
