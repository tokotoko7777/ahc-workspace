from evidence import *
import sys,subprocess
from datetime import datetime,timezone
assert not Path('FREEZE.json').exists()
arm=sys.argv[1];compare=sys.argv[2]
cohorts=['naturalA','naturalB','targetA','targetB']
results={};changes=[]
for u in cohorts:
 d=data(([u+'-old',u+'-window',u+'-ep',u+'-strong']if u=='naturalA'else[u])+[u+'-c'])
 n={'naturalA':108,'naturalB':156,'targetA':84,'targetB':84}[u];assert len(d['base'])==n
 z={};results[u]=z
 for ref in ['base',compare,'old220','pure']:
  z[ref]=summary(paired(d,ref,arm))
  if u.startswith('natural') and ref in ('base',compare,'old220'): assert passed(z[ref]),(u,ref,z[ref])
  if u.startswith('natural') and ref=='pure':assert z[ref]['geo']<1 and z[ref]['trim']<0
 changed=[x['file']for x,y in paired(d,'base',arm,lambda r:not eligible(r))if x['output_sha']!=y['output_sha']]
 assert not changed
 if u.startswith('natural'):
  assert not any(x['output_sha']!=y['output_sha']for x,y in paired(d,'base','shadow'))
  assert not any(x['output_sha']!=y['output_sha']for x,y in paired(d,'capep','solver'))
  if u=='naturalA':assert not any(x['output_sha']!=y['output_sha']for x,y in paired(d,'raw','solver'))
assert not any(Path('dev',x).exists()for x in ('hold-natural','hold-eligible','guard','stress'))
check_partition()
assert Path('checks/sites.txt').read_text().startswith('Gaussian checks: 85500')
names=['gate.md','incumbent.cpp','clean.py','production.inc','manual/DESIGN.md','library/gaussian_site.hpp','library/positive_hinge.hpp','tests/sites.cpp','checks/sites.txt','run.py','cohort.py','panel.py','evidence.py','freeze.py','hold.py','judge.py','formal.py','formal_audit.py','old-ledger.json','exclusions.txt','build/base',f'build/{compare}',f'build/{arm}',f'{arm}.cpp',f'{compare}.cpp','tools/target/release/tester','tools/target/release/gen']
for p in sorted(Path('results').glob('*.csv')):names.append(str(p))
files={x:sha(Path(x).read_bytes())for x in names}
m=dict(complete=True,frozen=True,time_utc=datetime.now(timezone.utc).isoformat(),scope='Q<10N and D>=3',arm=arm,control=compare,
       dev=results,files=files,compiler=subprocess.check_output(['g++','--version']).decode().splitlines()[0],
       binary_sha256=files[f'build/{arm}'],source_sha256=files[f'{arm}.cpp'],reference_ledger_git_blob_file='old-ledger.json',
       old_recheck='file index 0 modulo 50, n=100; all 5000 on substantive mismatch')
Path('FREEZE.json').write_text(json.dumps(m,indent=2)+'\n')
print('FROZEN',m['source_sha256'],m['binary_sha256'])
