from pathlib import Path
import hashlib,shutil,sys,tarfile
p=Path(__file__).resolve().parent
stage=p/'checkpoints/ahc045-certified-leaf-allocation'
raw=p/'checkpoints/ahc045-certified-leaf-allocation-raw'
def put(source,dest,root):
    if source.is_file():
        target=root/dest
        target.parent.mkdir(parents=True,exist_ok=True)
        shutil.copy2(source,target)
def file(s,d=None):put(p/s,d or s,stage)
for s in ['LICENSE','README.md','CURRENT.md','GATE_RESULT.md','TRIALS.md','PROOF.md','LIBRARY_FEEDBACK.md','NEXT_EXPERIMENT.md',
          'REPRODUCE.md','REPOSITORY.md','ARM_MAP.md','TOOLCHAIN.txt','GATE_DRAFT.md','AUTHENTIC_METHOD.md','OFFICIAL_EVIDENCE_201.md',
          'run_holdout.sh','run_authentic.sh','run_replay.sh','prepare_controls.sh','package.py']:
    file(s)
for folder in ['src','proposal','tests']:
    for f in sorted((p/folder).glob('*')):
        if f.suffix in ('.py','.cpp','.inc','.hpp','.md'):
            put(f,f.relative_to(p),stage)
for f in sorted((p/'results').glob('*')):
    if f.is_file() and f.suffix in ('.csv','.json','.tsv','.log','.sha256','.txt'):
        put(f,f.relative_to(p),stage)
file('dev/make.py');file('dev/make_holdout.py')
for d in sorted((p/'dev').glob('*')):
    for name in ('seeds.txt','meta.csv','manifest.json'):
        put(d/name,(d/name).relative_to(p),stage)
for f in sorted((p/'held').glob('*')):
    put(f,f.relative_to(p),stage)
prior=p/'import/publication'
for kind in ('seeds','excluded'):
    for f in sorted((prior/kind).glob('*.txt')):
        put(f,Path('history')/kind/f.name,stage)
for s in ('LICENSE','FREEZE.md','OFFICIAL_EVIDENCE.md','NEXT_EXPERIMENT.md'):
    put(prior/s,Path('history')/s,stage)
for f in sorted((p/'checkpoints').glob('*')):
    if f.is_file() and f.suffix in ('.sha256','.md','.PASSED'):
        put(f,Path('checkpoints')/f.name,stage)
for f in sorted((p/'authentic/audit').glob('*')):
    put(f,f.relative_to(p),stage)
file('authentic/FROZEN.txt')
file('official/archive/observed-order.txt')
for f in sorted((p/'bin').glob('*')):
    put(f,f.relative_to(p),raw)
for f in sorted((p/'results/fixed_tape').glob('*.json')):
    put(f,f.relative_to(p),raw)
for f in sorted((p/'authentic/rows').glob('*')):
    put(f,f.relative_to(p),raw)
for s in ('official/seeds.txt','official/jOO09LxU_v2.zip'):
    put(p/s,s,raw)
for s in ('ARM_MAP.md','CURRENT.md','README.md','REPRODUCE.md'):
    put(p/s,s,raw)
for root in (stage,raw):
    rows=[]
    for f in sorted(root.rglob('*')):
        if f.is_file() and f.name!='FILES.sha256':
            rows.append(f'{hashlib.sha256(f.read_bytes()).hexdigest()}  {f.relative_to(root).as_posix()}')
    (root/'FILES.sha256').write_text('\n'.join(rows)+'\n')
    dest=root.parent/(root.name+'-20261217.tar.gz')
    with tarfile.open(dest,'w:gz') as tf:tf.add(root,arcname=root.name)
    print(root,len(rows)+1,max(p.stat().st_size for p in root.rglob('*') if p.is_file()),
          hashlib.sha256(dest.read_bytes()).hexdigest(),dest.stat().st_size)
