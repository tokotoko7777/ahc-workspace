#!/usr/bin/env python3
"""Completed-official packaging only; scoring finishes before this tool can run."""
from pathlib import Path
import csv,json,hashlib,shutil,sys
root=Path('run/k5-formal-2000');stage=Path(sys.argv[1])
s=json.loads((root/'audit.json').read_text())
r=json.loads((root/'readback.json').read_text())
p=json.loads(Path('run/k5-formal-solo/solo.json').read_text())
assert p['pass_solo'] and s['cases']==2000
assert r['archived_judges_checked']==2000 and r['candidate_joint']==s['candidate_on_joint']
assert r['candidate_rank_equivalent']==s['candidate_rank_equivalent'] and r['old111_joint']==s['old111_on_joint']
assert not stage.exists()
for name in ('src','protocol','results','delivery','probe-inputs'): (stage/name).mkdir(parents=True)
shutil.copyfile('run/k5_live_pilot.cpp',stage/'src'/'k5_live_pilot.cpp')
for x in ('k5_formal_run_prepared.py','k5_formal_audit_prepared.py','k5_formal_readback_prepared.py',
          'plan_k5_formal_solo_independent.py','run_k5_formal_prepared.sh','replay.py','replay_bits.py',
          'make_k5_formal_submission.py','smoke_k5_formal_submission.py','package_k5_formal_final.py'):
    shutil.copyfile(Path('stage')/x,stage/'src'/x)
for x in ('k5-formal-approved-frozen.sha256','k5-formal-candidate-static.sha256'):
    shutil.copyfile(Path('stage')/x,stage/'protocol'/x)
for x in ('README.md','assets.json'):
    shutil.copyfile(Path('checkpoints/ahc048-k5-formal-preregistration')/x,stage/'protocol'/('REGISTERED_'+x))
for x in ('seed-method.json','independent-seeds.txt','exclusion-seeds.txt','exclusion-sources.json'):
    shutil.copyfile(Path('run/k5-formal-probe-plan')/x,stage/'protocol'/x)
for a in ('audit.json','readback.json','history-recalc.csv','run.json','raw-member-sha256.txt'):
    shutil.copyfile(root/a,stage/'results'/a)
for x in ('lock-start','solo-start','batch-start','batch-end','lock-end'):
    pth=Path('run/k5-formal-'+x+'.txt')
    if pth.exists():shutil.copyfile(pth,stage/'results'/(x+'.txt'))
shutil.copyfile('run/k5-formal-approved.log',stage/'results'/'run.log')
shutil.copyfile('run/k5-formal-verified/preflight.json',stage/'results'/'preflight.json')
shutil.copyfile('run/k5-formal-solo/solo.json',stage/'results'/'solo.json')
shutil.copyfile('run/k5-formal-solo/worker-6/results.csv',stage/'results'/'solo-scores.csv')
for v,n in [('run/k5-widegate/summary.json','wide-gate-summary.json'),
            ('run/k5-smallind/summary.json','small-gate-summary.json')]:
    shutil.copyfile(v,stage/'results'/n)
def csvload(p):return list(csv.DictReader(Path(p).open()))
def save(f,z):
    assert z
    with Path(f).open('w') as g:
        w=csv.DictWriter(g,z[0].keys());w.writeheader();w.writerows(z)
for x in ('audit-cases.csv','worst-absolute.csv','worst-relative.csv'):
    z=csvload(root/x)
    for row in z:row.pop('input_path',None)
    save(stage/'results'/x,z)
q=csvload('run/k5-formal-probe-plan/solo.csv')
for row in q:
    f=Path(row['input_path']);new=stage/'probe-inputs'/(row['file']+'.txt')
    shutil.copyfile(f,new)
    assert hashlib.sha256(new.read_bytes()).hexdigest()==row['input_sha']
    row['input_path']='probe-inputs/'+new.name
save(stage/'results'/'solo-inputs.csv',q)
for name in ('submit.cpp','submit.diff','g++-version.txt','smoke.json'):
    shutil.copyfile(Path('artifacts/k5-formal-delivery')/name,stage/'delivery'/name)
# Any additional read-only validation/recovery logs, if present, are kept separate from preregistered program.
for name in ('audit-recovery.diff','audit-initial-error.txt'):
    if (root/name).is_file():shutil.copyfile(root/name,stage/'results'/name)
