#!/usr/bin/env python3
"""Strict post-gate reproduction only. No downloads; run only after resource coordination.
python3 -B authentic.py {prepare,run,audit} TOOLS HOLDOUT SOURCES PREVIOUS OUT [start end]
SOURCES contains the four official files under the names in relative.py.
PREVIOUS is ../ahc061-conditional-epsilon-root-risk/results/authentic.
Use one physical CPU and export AHC061_LOCK shared with all other timing jobs.
"""
from pathlib import Path
import csv,sys,os,json,subprocess
from relative import sha,sha256
assert len(sys.argv) in (7,9)
step=sys.argv[1]
here=Path(__file__).resolve().parent
tools,held,src,previous,out=[Path(x).resolve() for x in sys.argv[2:7]]
def py(f,*args):
    subprocess.run([sys.executable,'-B',here/f,*args],check=True)
assert step in ('prepare','run','audit')
gate=held/'gate.json';freeze=held/'freeze.json'
py('hold_gate.py',held,gate,freeze,'--audit')
g=json.loads(gate.read_text())
assert g['passed'] and all(g['checks'].values()),'frozen candidate rejected'
cfg=json.loads(freeze.read_text())
solver=held/'controls'/'candidate'
gen=tools/'target'/'release'/'gen'
tester=gen.with_name('tester')
assert cfg['binaries']['candidate']==[sha(solver)] and sha(tester)==cfg['tester']
for k,v in sha256.items():assert sha(src/k)==v,k
target=out/'inputs'/'authentic'
if step=='prepare':
    target.mkdir(parents=True,exist_ok=True)
    seeds=(src/'seeds').read_text().splitlines()
    assert len(set(seeds))==len(seeds)==3000
    assert set(seeds)<=set((here/'excluded.txt').read_text().split())
    for t in held.glob('inputs/*/meta.csv'):
        assert not {z['seed'] for z in csv.DictReader(t.open())}&set(seeds)
    proc=subprocess.run([gen,src/'seeds','-d',target/'in','-v'],text=True,capture_output=True,check=True)
    metadata=list(csv.DictReader((src/'metadata').open()))
    produced=list(csv.DictReader(proc.stdout.splitlines()))
    assert len(metadata)==len(produced)==3000
    old={}
    for f in previous.glob('cases-*.csv'):
        for row in csv.DictReader(f.open()):
            assert row['case'] not in old
            old[row['case']]=row
    assert len(old)==3000
    with (target/'meta.csv').open('w') as f:
        w=csv.writer(f,lineterminator='\n')
        w.writerow(('file','seed','M','U','sha256'))
        for i,(s,x,y) in enumerate(zip(seeds,metadata,produced,strict=True)):
            a=f'{i:04d}';z=old[a]
            assert x['file']==a==y['file'] and x['seed']==s
            assert all(x[k]==y[k]==z[k] for k in ['seed','M','U'])
            inp=target/'in'/(a+'.txt')
            h=sha(inp)
            assert h==z['input_sha']
            assert inp.read_text().splitlines()[0].split()==['10',x['M'],'100',x['U']]
            w.writerow((a,s,x['M'],x['U'],h))
elif step=='run':
    assert len(os.sched_getaffinity(0))==1 and os.environ.get('AHC061_LOCK')
    start,end=map(int,sys.argv[7:9]) if len(sys.argv)==9 else (0,3000)
    assert 0<=start<end<=3000 and start%24==end%24==0
    for i in range(start,end,24):
        py('bench.py',tester,target,out/'runs'/f'batch-{i:04d}','--locked','--start',str(i),'--end',str(i+24),'candidate='+str(solver))
else:
    py('relative.py',gate,freeze,src,previous,out/'runs',out/'audit')
