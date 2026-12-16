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
assert (p/'checkpoints/TERMINAL.sha256').is_file()
assert (p/'checkpoints/FREEZE.md').is_file()
for old_manifest in (p/'dev').glob('dev*/manifest.json'):
    spec=json.loads(old_manifest.read_text())
    used.update(int(r['seed']) for r in spec['rows'])
used.update(int(r['seed']) for r in json.loads((p/'dev/kernel/manifest.json').read_text())['rows'])
sizes={'hold_nat':(56,None),'hold_150':(12,(150,5,650)),
       'hold_300':(12,(300,8,1550)),'hold_375':(12,(375,12,2250))}
selected=sys.argv[2:]
for split in selected:
    count,stress=sizes[split]
    d=p/'dev'/split; d.mkdir(exist_ok=True)
    seed= [int.from_bytes(hashlib.sha256(f'AHC045/frozen-terminal-final-holdout-20261217/r1/{split}/{i}'.encode()).digest()[:8],'little') for i in range(count)]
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
