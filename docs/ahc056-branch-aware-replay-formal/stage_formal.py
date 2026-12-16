#!/usr/bin/env python3
"""Create separate compact public-safe evidence and a durable replay pack."""
import csv,hashlib,json,shutil,sys
from pathlib import Path
r=Path(sys.argv[1]);out=Path(sys.argv[2])
vis,gen=map(Path,sys.argv[3:5])
dest=out/'ahc056-branch-aware-replay-formal'
raw=out/'ahc056-branch-aware-replay-formal-raw'
assert not dest.exists()and not raw.exists()
dest.mkdir(parents=True);raw.mkdir()
def shaf(p):return hashlib.sha256(p.read_bytes()).hexdigest()
a=json.loads((r/'audit/summary.json').read_text());assert a['cases']==2000 and a['historical_participants']==1105
for f in ['README.md','RESULTS_PROVENANCE.md','HOLDOUT_GATE.md','HELD_GATE.json','OFFICIAL_EVIDENCE.md','rank.py','bench.py','run_shard.py',
 'run_formal.sh','stage_formal.py','verify_pack.py','verify.sh','rank_vector.py','serial_check.py','write_report.py','LICENSE','TOOLCHAIN.txt']:
 shutil.copy2(r/f,dest/f)
shutil.copytree(r/'source',dest/'source')
shutil.copytree(r/'audit',dest/'audit')
shutil.copytree(r/'runtime',dest/'runtime',ignore=shutil.ignore_patterns('*.out','*.svg'))
shutil.copy2(r/'generated.csv',dest/'formal-input-manifest.csv')
shutil.copy2(r/'EXECUTABLE_SHA256SUMS',dest/'EXECUTABLE_SHA256SUMS')
runtime={'gen_sha256':shaf(gen),'vis_sha256':shaf(vis),
         'official_tool_zip_sha256':'51954f94791b30020d983a87ec442bdf6aeff8a393814fed4f3745c8ea655ad7'}
(dest/'official-tool-hashes.json').write_text(json.dumps(runtime,indent=2)+'\n')
for f in ('in','outputs','results','prior'):
 shutil.copytree(r/f,raw/f)
if (r/'serial-output').is_dir():shutil.copytree(r/'serial-output',raw/'serial-output')
for f in ('source','official'):
 (raw/f).mkdir()
for name in ('new.cpp','old.cpp','SHA256SUMS'):
 shutil.copy2(r/'source'/name,raw/'source'/name)
for name in ('official-inputs.csv','official-seeds.txt','official-scores.csv'):
 shutil.copy2(r/'official'/name,raw/'official'/name)
shutil.copy2(r/'generated.csv',raw/'generated.csv')
rank_raw=(r/'official/official-ranks.json').read_bytes()
winner=next(x for x in json.loads(rank_raw)if x['Place']==1)
((raw/'official')/'results-identity.json').write_text(json.dumps({'Place':winner['Place'],
  'UserScreenName':winner['UserScreenName'],'source':'https://atcoder.jp/contests/ahc056/results/json',
  'official_results_json_sha_observed':hashlib.sha256(rank_raw).hexdigest()},indent=2)+'\n')
for d in (dest,raw):
 files=sorted(x for x in d.rglob('*')if x.is_file())
 (d/'SHA256SUMS').write_text(''.join(f'{shaf(p)}  {p.relative_to(d)}\n'for p in files))
 print(d.name,len(files)+1,max(x.stat().st_size for x in files))
