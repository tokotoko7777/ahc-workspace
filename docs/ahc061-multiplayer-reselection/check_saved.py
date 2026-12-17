"""Validate the saved case-level tables; no inputs, network or new contest runs."""
import csv,sys,hashlib,json
from pathlib import Path
from relative import points,other
H=Path(__file__).resolve().parent
R=H/'results'
for d in [1,2,3,5,7,19,1000,65536,10**9,2*10**9]:
    for x in [0,1,2,d//2,d-1,d]:assert points(x,d)==other(x,d)
assert points(1,2*10**9)==1
totals=json.loads((R/'totals.json').read_text())
sources=json.loads((R/'source.json').read_text())
for x,h in sources.items():
    if (H/x).exists():assert hashlib.sha256((H/x).read_bytes()).hexdigest()==h
excluded=set((H/'excluded.txt').read_text().split())
assert len(excluded)==3587
allseeds=set()
for src in sorted((H/'seeds').glob('*.csv')):
    rows=list(csv.DictReader(src.open()))
    s={x['seed'] for x in rows}
    assert len(s)==len(rows) and not s&allseeds and not s&excluded
    allseeds.update(s)
for key,table in totals.items():
    d=R/key
    meta=json.loads((d/'meta.json').read_text())
    rows=list(csv.DictReader((d/'cases.csv').open()))
    assert len(rows)==table['outputs'] and max(float(v['wall']) for v in rows)<2.
    assert all(z['seed'] in allseeds for z in rows)
    assert set(table['arms'])==set(meta['arms'])
    assert table['arms']=={k:sum(int(z['score']) for z in rows if z['arm']==k) for k in table['arms']}
    s={(x['seed'],x['arm'],x['rep']):x for x in rows}
    assert len(s)==len(rows)
    if key in ('pilot','initial','speed'):
        a,b={'pilot':('old44','shadow'),'initial':('old32','shadow'),'speed':('early','fast')}[key]
        for seed,k,rep in s:
            if k!=a:continue
            assert s[seed,a,rep]['moves']==s[seed,b,rep]['moves']
            assert s[seed,a,rep]['telemetry']==s[seed,b,rep]['telemetry']
proof=json.loads((R/'checks.json').read_text())['multi']
assert proof['test_cdf']['n']==4147200 and proof['test_cdf']['eps_mismatch']==0
assert proof['test_replay']['tests']==1274208
pairs=list(csv.DictReader((R/'branch.csv').open()))
assert len(pairs)==108
for k in ('root','eps','both'):
    r=[z for z in pairs if z['arm']==k]
    assert len(r)==36
    print(k,'first divergence counts',*[sum(int(z['phase'])==i for z in r) for i in range(4)])
print('seeds',len(allseeds),'excluded',len(excluded),'verified rows',sum(p['outputs'] for p in totals.values()))
D=R/'holdout'
if (D/'freeze.json').exists():
    import subprocess,tempfile
    sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
    record=json.loads((D/'freeze.json').read_text())
    for n,h in record['inputs'].items():assert sha(H/n)==h,n
    for f in sorted(D.glob('inputs/*/meta.csv')):
        assert sha(f)==sha(H/'seeds'/(f.parent.name+'.csv'))
    for f in D.glob('runs/*/meta.json'):
        meta=json.loads(f.read_text())
        assert meta['runner']==record['inputs']['bench.py']
        assert meta['replay']==record['inputs']['replay.py']
    if (D/'gate.json').exists():
        subprocess.run([sys.executable,'-B',H/'hold_gate.py',D,D/'gate.json',D/'freeze.json','--audit'],
                       stdout=subprocess.PIPE,check=True)
        print('frozen holdout passed:',json.loads((D/'gate.json').read_text())['passed'])
