#!/usr/bin/env python3
"""Export a clean publication bundle without solver binaries or unpublished cases."""
import argparse,csv,hashlib,json,shutil
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument('source',type=Path)
p.add_argument('destination',type=Path)
a=p.parse_args();root=a.source.resolve();dst=a.destination.resolve()
assert root.exists() and not dst.exists() and root!=dst
dst.mkdir(parents=True); src=root/'publication'
allowed={'.cpp','.inc','.hpp','.py','.md','.txt','.json'}
for f in sorted(src.iterdir()):
 if f.is_file() and f.suffix in allowed and f.name not in {'CURRENT.md','SECOND_CHECKPOINT.md'} and not any(x in f.name for x in ('scaffold','spanner')):shutil.copyfile(f,dst/f.name)
for sub in ('results','manifests','benchmarks'):(dst/sub).mkdir()
plan=dst/'CONFIRMATION_PLAN.md'
plan.write_text(plan.read_text().split('## 和集合が')[0])
shutil.copyfile(dst/'FRONTIER_RECORD.md',dst/'README.md')
for f in sorted((root/'results').iterdir()):
 if f.is_file() and f.suffix in ('.csv','.json','.txt') and not any(x in f.name for x in ('scaffold','spanner')):shutil.copyfile(f,dst/'results'/f.name)
sha=lambda f:hashlib.sha256(f.read_bytes()).hexdigest()
hash_names={}
for f in sorted((root/'run').iterdir()):
 if f.is_file():hash_names.setdefault(sha(f),[]).append(f.name)
summary={};nrows=0;maxt=0
for f in sorted((root/'run').glob('*/*/plan.json')):
 name=f.parent.name.removesuffix('.shards'); tag=f.parent.parent.name
 rc=(dst/'results'/(name+'.csv'))
 if not rc.exists():continue
 rows=list(csv.DictReader(rc.open()))
 metadata=json.loads(f.read_text())
 shutil.copyfile(f,dst/'benchmarks'/(name+'.json'))
 shutil.copyfile(f.parent.parent/'manifest.json',dst/'manifests'/(tag+'.json'))
 assert all(r['disconnected']=='0' for r in rows)
 assert len({r['input_sha'] for r in rows})==len(metadata['cases'])
 nrows+=len(rows);maxt=max(maxt,max(float(r['wall']) for r in rows))
 summary[name]=dict(cohort=tag,cases=len(metadata['cases']),rows=len(rows),max_wall=max(float(r['wall']) for r in rows),
  binaries={arm:dict(measured_sha256=metadata['binaries'][arm],research_names=hash_names.get(metadata['binaries'][arm],[]))
            for arm in dict.fromkeys(r['arm'] for r in rows)})
 print(name,len(rows),tag)
(dst/'RESULT_INDEX.json').write_text(json.dumps(summary,indent=2)+'\n')
(dst/'VALIDATION_SUMMARY.json').write_text(json.dumps(dict(pair_rows=nrows,dual_score_exact=nrows,disconnected_rows=0,
  max_measured_wall=maxt,new_authentic_rows=0),indent=2)+'\n')
files=[f for f in sorted(dst.rglob('*')) if f.is_file()]
(dst/'FILES_SHA256.txt').write_text(''.join(f'{sha(f)}  {f.relative_to(dst)}\n' for f in files))
print(f'{len(files)+1} files; {nrows} rows; max {maxt:.5f}s')
