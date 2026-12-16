from pathlib import Path
import argparse,csv,hashlib,json,subprocess
from collections import Counter
ap=argparse.ArgumentParser()
ap.add_argument('splits',nargs='+')
a=ap.parse_args()
p=Path(__file__).resolve().parent.parent
seeds=p/'official/seeds.txt'
assert hashlib.sha256(seeds.read_bytes()).hexdigest()=='e4cb8e03f20f6a97dd082c75ad60cc31447bd24b5b3ebe5e64af4ac28712b618'
used=set(map(int,seeds.read_text().split()))|set(map(int,(p/'history/excluded-used-seeds.txt').read_text().split()))
for f in (p/'dev').glob('*/manifest.json'):
    if f.parent.name not in a.splits:
        used.update(int(z['seed']) for z in json.loads(f.read_text())['rows'])
defs={'trace_nat':(24,None),'trace_mid':(12,(200,6,1550)),'trace_dense':(12,(355,9,1900)),
      'dev_nat':(22,None),'dev_mid':(14,(215,7,1800)),'dev_dense':(12,(365,10,1650)),
      'dev2_nat':(24,None),'dev2_mid':(12,(163,5,1150)),'dev2_dense':(14,(325,8,2100)),
      'dev3_nat':(16,None),'dev3_mid':(12,(225,6,1450)),'dev3_dense':(12,(335,10,1800)),
      'dev4_nat':(20,None),'dev4_mid':(12,(198,6,1700)),'dev4_dense':(14,(348,10,1900)),
      'dev4_narrow':(8,(310,3,1450)),'dev5_nat':(18,None),'dev5_mid':(14,(198,7,1450)),'dev5_dense':(12,(330,10,1800)),'dev5_narrow':(8,(306,3,1350)),'dev6_nat':(16,None),'dev6_mid':(13,(197,7,1500)),'dev6_dense':(15,(347,10,1750)),'dev7_nat':(20,None),'dev7_dense':(12,(342,10,1850)),'dev8_nat':(22,None),'dev8_mid':(12,(190,7,1500)),'dev8_dense':(14,(337,10,1700)),'dev8_narrow':(8,(318,3,1500)),'hold_nat':(60,None),'hold_mid':(14,(185,7,950)),'hold_dense':(16,(355,10,2000)),
      'hold_narrow':(12,(300,3,1500))}
for split in a.splits:
    if split.startswith('hold_'):
        assert (p/'checkpoints/FREEZE.md').is_file() and (p/'checkpoints/GATE.sha256').is_file()
    n,forced=defs[split]
    d=p/'dev'/split;d.mkdir(exist_ok=True)
    ss=[int.from_bytes(hashlib.sha256(f'AHC045/two-certified-leaves-20261217/phase2/{split}/{i}'.encode()).digest()[:8],'little') for i in range(n)]
    assert not used.intersection(ss) and len(set(ss))==n
    used.update(ss)
    f=d/'seeds.txt';f.write_text(''.join(f'{i}\n' for i in ss))
    flags=[] if forced is None else [w for s,y in zip(('M','L','W'),forced,strict=True) for w in (f'--{s}',str(y))]
    meta=subprocess.check_output([p/'official/gen',f,'-v','-d',d/'in',*flags],text=True)
    (d/'meta.csv').write_text(meta)
    rows=list(csv.DictReader(meta.splitlines()))
    assert [int(r['seed']) for r in rows]==ss
    for r in rows:r['sha256']=hashlib.sha256((d/'in'/(r['file']+'.txt')).read_bytes()).hexdigest()
    (d/'manifest.json').write_text(json.dumps(dict(split=split,flags=flags,rows=rows),indent=2)+'\n')
