#!/usr/bin/env python3
"""Build a research-only handoff. Official generated inputs remain reproducible from seed tables."""
import argparse,csv,gzip,hashlib,json,shutil,tarfile
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument('--private',action='store_true');p.add_argument('--allow-pending',action='store_true')
x=p.parse_args()
r=Path(__file__).resolve().parent
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
docs='README.md DESIGN.md D2_PLAN.md D3_PLAN.md PROOF.md LEARNING.md TRIALS.md REPRODUCE.md NEXT_EXPERIMENT.md LIBRARY_FEEDBACK.md LICENSE TOOLCHAIN.txt'.split()
common=docs+['package.py','compile.sh','run_diag.sh','run_dev2.sh','run_dev3.sh']
if not x.allow_pending:
 assert (r/'README.md').is_file() and (r/'results/d2-summary.json').is_file()
 assert sum(sum(1 for _ in csv.DictReader(z.open())) for z in (r/'results').glob('d2-*.csv'))==108
for pat in ['src/*.py','src/*.inc','library/*.hpp','examples/*.cpp','tests/*.py','tests/*.cpp',
            'results/d1r-*.csv','results/d2-*.csv','results/d3-*.csv','results/tape-*.csv','results/*summary.json','results/d1-*.json','results/d2-active-failure.json','results/d3-active-failure.json',
            'dev/*.py','dev/*.json','dev/*/manifest.json','dev/*/seeds.txt','dev/*/meta.csv',
            'history/excluded-used-seeds.txt','history/d1-original/src/diagnose.cpp','checkpoints/d*-source.sha256',
            'logs/d1r.log','logs/d2.log','logs/d3.log','logs/d2-conclusion.log','logs/d3-conclusion.log','logs/d1-*.log','logs/d2-active-failure.log','logs/d3-active-failure.log','logs/deferred-submit-check.log','logs/sort.log','logs/smoke*.log']:
 common.extend(str(z.relative_to(r)) for z in sorted(r.glob(pat)))
common += [f'src/{k}.cpp' for k in ('incumbent','mix','mix_shadow','mix_near','receipt','deferred','deferred_control')]
common += ['official/seeds.txt']
if (r/'results/conclusion.json').is_file():common.append('results/conclusion.json')
paths=sorted({Path(s) for s in common if (r/s).is_file()})
assert paths and all(not any(part in ('.git','raw','bin') for part in z.parts) for z in paths)
dst=r/'checkpoints/publish-git/ahc045-anchored-quotient'
dst.mkdir(parents=True,exist_ok=True)
for z in paths:
 to=dst/z
 to.parent.mkdir(parents=True,exist_ok=True)
 shutil.copy2(r/z,to)
flat=dst/'FILES.sha256'
flat.write_text(''.join(f'{sha(dst/z)}  {z}\n' for z in paths))
assert all(sha(r/z)==sha(dst/z) for z in paths)
print(f'Git-ready {len(paths)+1} files, {sum((dst/z).stat().st_size for z in paths)+flat.stat().st_size} B, SHA(files)={sha(flat)}')
if x.private:
    allp=sorted({*paths,*(z.relative_to(r) for z in (r/'raw').rglob('*') if z.is_file()),
                *(z.relative_to(r) for z in (r/'results').glob('*') if z.is_file())})
    target=r/'checkpoints/AHC045-20261217-anchored-quotient.tar.gz'
    with target.open('wb') as f, gzip.GzipFile(filename='',mode='wb',fileobj=f,mtime=0) as g, tarfile.open(fileobj=g,mode='w') as tar:
      for z in allp:
        name=str(z)
        a=tar.gettarinfo(str(r/z),arcname=name)
        a.mtime=0;a.uid=a.gid=0;a.uname=a.gname='';a.pax_headers={}
        with (r/z).open('rb') as q:tar.addfile(a,q)
    with tarfile.open(target,'r:gz') as t:
        got={a.name:hashlib.sha256(t.extractfile(a).read()).hexdigest() for a in t if a.isfile()}
    assert got=={str(z):sha(r/z) for z in allp}
    print(f'{target.name}: {target.stat().st_size} B, {len(allp)} files, sha256={sha(target)}')
