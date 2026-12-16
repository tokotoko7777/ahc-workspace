from pathlib import Path
import csv,hashlib,json,subprocess,sys
p=Path(__file__).resolve().parent.parent
gen=Path(sys.argv[1]).resolve()
with (p/'official/seeds.txt').open('rb') as f:
    assert hashlib.sha256(f.read()).hexdigest()=='e4cb8e03f20f6a97dd082c75ad60cc31447bd24b5b3ebe5e64af4ac28712b618'
used=set(map(int,(p/'official/seeds.txt').read_text().split()))
assert len(used)==3000
old=p/'import/publication'
for fn in list((old/'excluded').glob('*.txt'))+list((old/'seeds').glob('*.txt')):
    used.update(map(int,fn.read_text().split()))
sizes={'dev1':(18,None), 'dev1_dense':(10,(300,8,1400)), 'dev2':(24,None),
       'dev2_dense':(12,(345,8,2000)), 'kernel':(18,(310,12,1500)), 'dev3':(20,None), 'dev3_dense':(15,(320,9,1550)),
       'dev3_few':(7,(90,6,1800)), 'dev4':(24,None), 'dev4_mid':(14,(155,9,1600)), 'dev5':(18,None), 'dev5_mixed':(14,(185,5,1600))}
selected=sys.argv[2:]
for split in selected:
    count,stress=sizes[split]
    d=p/'dev'/split; d.mkdir(exist_ok=True)
    seed= [int.from_bytes(hashlib.sha256(f'AHC045/optional-boundary-matching-20261217/r1/{split}/{i}'.encode()).digest()[:8],'little') for i in range(count)]
    assert len(set(seed))==count and not used.intersection(seed)
    used.update(seed)
    seedfile=d/'seeds.txt';seedfile.write_text(''.join(f'{s}\n' for s in seed))
    flags=[] if stress is None else [w for s,x in zip(('M','L','W'),stress,strict=True) for w in (f'--{s}',str(x))]
    meta=subprocess.check_output([gen,seedfile,'-v','-d',d/'in',*flags],text=True)
    (d/'meta.csv').write_text(meta)
    rows=list(csv.DictReader(meta.splitlines()))
    assert [int(r['seed']) for r in rows]==seed
    for r in rows:r['sha256']=hashlib.sha256((d/'in'/(r['file']+'.txt')).read_bytes()).hexdigest()
    (d/'manifest.json').write_text(json.dumps(dict(split=split,rng='SHA256 little-endian over independent split tags',flags=flags,rows=rows),indent=2)+'\n')
