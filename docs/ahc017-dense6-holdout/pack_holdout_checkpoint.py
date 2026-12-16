#!/usr/bin/env python3
"""Capture completed solution/score shards only, with actual byte identity."""
from pathlib import Path
import argparse,hashlib,json,shutil
p=argparse.ArgumentParser();p.add_argument('dest',type=Path);a=p.parse_args()
root=Path(__file__).resolve().parent;dest=a.dest.resolve()
def sha(x):return hashlib.sha256(x.read_bytes()).hexdigest()
def copy(src):
    q=dest/src.relative_to(root);q.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(src,q);return q
for x in ('GATE.md','HOLDOUT_IDENTITY.sha256','HOLDOUT_BINARIES.sha256','FROZEN_SOURCES.sha256','run_holdout.sh','evaluate_gate.py','build.sh'):
    copy(root/x)
copy(Path(__file__).resolve())
for x in sorted((root/'src').iterdir()):
    if x.is_file():copy(x)
for c in ('frozenholdout','frozenstress'):
    coh=root/'run'/c
    copy(coh/'manifest.json');sh=coh/(c+'.shards')
    for x in sorted(sh.glob('*.json')):
        q=copy(x)
        if x.name=='plan.json' or x.name.endswith('.score.json'):continue
        val=json.loads(q.read_text())
        f=coh/(val['file']+'.'+val['arm']+'.'+c+'.out')
        assert sha(f)==val['out_sha']
        copy(f)
    if (coh/(c+'.wall.json')).exists():copy(coh/(c+'.wall.json'))
for x in sorted((root/'results').iterdir()):
    if x.is_file() and x.suffix in ('.csv','.json','.md'):copy(x)
ls=[q for q in sorted(dest.rglob('*')) if q.is_file() and q.name!='FILES.sha256']
(dest/'FILES.sha256').write_text(''.join(f'{sha(q)}  {q.relative_to(dest)}\n' for q in ls))
print('count',len(ls),'outputs',sum(q.suffix=='.out' for q in ls))
