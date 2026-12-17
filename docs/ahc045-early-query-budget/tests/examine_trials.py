"""Read-only summary check: seed identity, trial output row counts, paired development and holdout."""
from pathlib import Path
import csv,json,hashlib,statistics
from collections import Counter
from summary import collect,compare
d=Path('dev');r=Path('results')
spec=json.loads((d/'spec.json').read_text())
s=set(Path('history/excluded-used-seeds.txt').read_text().split())
assert len(s)==1957
used={}
for tag in spec:
    a=json.loads((d/tag/'manifest.json').read_text())
    assert len(a['rows'])==spec[tag][0]
    for i,row in enumerate(a['rows']):
        q=row['seed']
        assert q not in used and q not in s
        assert int(q)==int.from_bytes(hashlib.sha256(f'ahc045-after-initial-20261217-fresh/v2/{tag}/{i}'.encode()).digest()[:8],'little')
        used[q]=row
assert len(used)==428
dev=0
for f in sorted(r.glob('*.csv')):
    name=f.stem
    if not name.startswith(('diag_','v1-','v2-','v3-','v4-','v5-','rerun','solo','gate-hold_')):continue
    for row in csv.DictReader(f.open()):
        assert row['input_sha']==used[row['seed']]['sha256'] and int(row['score'])>0 and float(row['wall'])<2 and int(row['queries'])<=400
        assert int(row['exact_small'])+int(row['subset_small'])==int(row['eligible_small'])
        dev+=int(not name.startswith('gate-'))
assert dev==1721,dev
for tag,primary,exp,n in [('v1','fast',5,71),('v2final','broad',6,74),('v3final','fused',7,62),('v4','reask',3,34),('v5','nominee',5,46)]:
    files=sorted(r.glob(tag[:2]+'-*.csv'))
    inputs=[f.with_name('isolate-'+f.name) if f.name.startswith(('v2-','v3-')) and '_nat' in f.name else f for f in files]
    g=list(collect(inputs).values())
    assert len(g)==n and all(len(q)==exp for q in g)
    target=json.loads((r/(tag+'-summary.json')).read_text())['all']
    for k,t in target['stats'].items():
        assert t['score']==sum(int(v[k]['score']) for v in g)
        assert t['queries']==sum(int(v[k]['queries']) for v in g)
    for k,obs in target['vs'].items():
        for field in ['score','initial','final_mst']:
            q=compare(g,primary,k,field)
            assert q==obs[field],(tag,k,field)
    print(tag,n,exp,'arms verified')
old=list(csv.DictReader((r/'fixed.csv').open())); assert len(old)==200
print('Fixed total times, counts:',[sum(int(x[k]) for x in old) for k in ['prior_total','new_total','cap','candidates']])
print('428 new manifest rows, 1,721 development trials verified')
