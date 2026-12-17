from evidence import *
from analyze import arm,bench
from datetime import datetime,timezone
import subprocess,sys
candidate,heavy=sys.argv[1:3]
assert not Path('FREEZE.json').exists()
assert check_partition()==192
assert not any(Path('dev',x).exists()for x in ('hold-natural','hold-eligible','guard','stress'))
result={};diag={};raw={}
for tag in ['A','B']:
 refs={'base':arm(tag,'mix','solver'),'oldwork':arm(tag,'controls',heavy)}
 ref=arm(tag,'mix',candidate)
 dev=arm(tag,'static','solver')
 assert [x['output_sha']for x in ref]==[x['output_sha']for x in dev]
 assert [x['file'] for x in refs['base']]==[x['file']for x in dev]
 info={};result[tag]=info
 for alias,z in refs.items():
  assert all(x['input_sha256']==y['input_sha256']for x,y in zip(z,dev,strict=True))
  info[alias]=summary(list(zip(z,dev,strict=True)));assert passed(info[alias]),info[alias]
 diag[tag]=dict(mix=bench(tag),controls=bench(tag,'controls'))
 raw[tag]=dict(input_count=len(dev),output_matches=len(dev),previous_source=candidate)
allcpu=sum(diag[t]['mix'][candidate]['cpu_new']for t in ['A','B'])
options={}
for k in ['cw55','cp55','cp35','cdepth']:
 x=[diag[t]['controls'][k]for t in ['A','B']]
 ratio=sum(z['cpu_new']for z in x)/allcpu
 options[k]=dict(cpu_ratio=ratio,score=sum(z['candidate']for z in x))
ok=[k for k in options if abs(1-options[k]['cpu_ratio'])<=.15]
if ok:assert heavy==min(ok,key=lambda k:options[k]['score']),(heavy,options)
assert Path('checks/order-check.txt').read_text().startswith('1056 parameter pairs')
assert Path('checks/lattice-check.txt').read_text().startswith('rank joins/meets 345468')
assert Path('checks/sites.txt').read_text().startswith('Gaussian checks: 85500')
names=('gate.md incumbent.cpp solver.cpp oldwork.cpp library/truncated_order_exp.hpp tests/order.cpp tests/lattice.cpp checks/order-check.txt '
       'checks/lattice-check.txt checks/sites.txt run.py cohort.py panel.py evidence.py analyze.py freeze.py hold.py judge.py formal.py '
       'formal_audit.py second_rank.py pair_summary.py old-ledger.json exclusions.txt build/base build/oldwork build/solver '
       'tools/target/release/tester tools/target/release/gen').split()
for p in sorted(Path('results').glob('*')):names.append(str(p))
for p in sorted(Path('dev').glob('*/manifest.csv')):names.append(str(p))
files={k:sha(Path(k).read_bytes())for k in names}
assert files['incumbent.cpp']=='62e1af6fa41a0b9771226fefd7b4944bba785dfb5099e3c19ef9d76f7d16e318'
assert files['build/base']=='e9dfc6635ded9bbc0ccf58cb5ea853560e9f8a24093899455e44a18cb70cdc53'
m=dict(complete=True,frozen=True,time_utc=datetime.now(timezone.utc).isoformat(),scope='Q>=10N and D>=3',arm='solver',control='oldwork',
       named_arm=candidate,named_control=heavy,control_options=options,dev=result,diagnostic=diag,static_verified=raw,files=files,
       compiler=subprocess.check_output(['g++','--version']).decode().splitlines()[0],
       binary_sha256=files['build/solver'],source_sha256=files['solver.cpp'],reference_ledger_digest='old-ledger.json',
       old_recheck='file index 0 modulo 50, n=100; all 5000 on any score or transcript mismatch')
Path('FREEZE.json').write_text(json.dumps(m,indent=2)+'\n')
print('FROZEN',m['source_sha256'],m['binary_sha256'],m['time_utc'])
print('freeze_sha256',sha(Path('FREEZE.json').read_bytes()))
