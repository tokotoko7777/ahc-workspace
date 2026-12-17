import csv,hashlib,sys,subprocess
from pathlib import Path
stage=Path(sys.argv[1]).resolve();out=Path(sys.argv[2]).resolve()
old=(stage/'official/formal-seeds.txt').read_bytes()
assert hashlib.sha256(old).hexdigest()=='e93b5367e87f49c8fe325dbeb0f8daa331d23481c1eb533ff032c7978e39ae04'
avoid=set(map(int,old.split()))
assert len(avoid)==2000
files=list((stage/'run').glob('*/seeds.txt'))
for p in files:
    for val in p.read_bytes().split():
        if val.isdigit():avoid.add(int(val))
seeds=[int.from_bytes(hashlib.sha256(f'AHC048/K6-q30-branch-count/20261217/fixed-v1/{i}'.encode()).digest()[:8],'big') for i in range(2)]
assert len(set(seeds))==2 and not set(seeds)&avoid
out.mkdir(parents=True,exist_ok=False)
(out/'seeds.txt').write_text(''.join(f'{n}\n' for n in seeds))
gen=stage/'official/tools/target/release/gen'
assert gen.is_file()
z=subprocess.run([gen,out/'seeds.txt','--K','6','--T','16006','-d',out/'in','-v'],check=True,capture_output=True,text=True)
rows=list(csv.DictReader(z.stdout.splitlines()))
assert [int(x['seed']) for x in rows]==seeds
for r in rows:
    assert r['K']=='6' and r['T']=='16006'
    r['input_sha256']=hashlib.sha256((out/'in'/f"{r['file']}.txt").read_bytes()).hexdigest()
with (out/'meta.csv').open('w') as f:
    w=csv.DictWriter(f,list(rows[0]),lineterminator='\n');w.writeheader();w.writerows(rows)
print(f'fresh seeds {seeds}; checked on exclusion ledger only: {len(avoid)} distinct, {len(files)} previous dev lists')
