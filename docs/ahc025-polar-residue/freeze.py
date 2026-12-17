import json,hashlib,shutil,csv
from pathlib import Path
from evidence import *
assert not Path('FREEZE.json').exists()
assert not Path('gate.json').exists()and not list(Path('dev').iterdir())
src=Path('../d2-residue')
files={}
for k in ['d2-dev-01','d2-dev-02','d2-dev-03','d2-dev-04','d2-mid','d2-B','joined-A','joined-B']:
 dest=Path('dev-ledger');dest.mkdir(exist_ok=True)
 f=dest/(k+'.csv')
 shutil.copyfile(src/'results'/f.name,f)
 files[str(f)]=sha(f.read_bytes())
for k in ['checks/integrated.log','checks/mid-diagnostic.csv','checks/mid-diagnostic.json','checks/optjoint.txt','checks/polar_joint.txt','checks/optimal.txt','checks/synthetic.txt','checks/synthetic-fold.txt','checks/polar_tail.txt']:
 f=Path(k);shutil.copyfile(src/f,f);files[str(f)]=sha(f.read_bytes())
arms=['base','mid2','matched','solver']
def raw(k,a):
 return {r['seed']:r for r in csv.DictReader(Path('dev-ledger',k+'.csv').open())if r['arm']==a}
expected={'A':(96,3722746,598646,513646),'B':(192,7035092,1461292,1300392)}
stats={}
for cohort,(count,old,ctrl,new)in expected.items():
 tag='d2-dev-04'if cohort=='A'else'd2-B'
 tr='joined-'+cohort
 base=raw(tag,'second');solver=raw(tr,'solver');matched=raw(tr,'matched')
 assert len(base)==count and set(base)==set(solver)==set(matched)
 assert tuple(sum(int(r['score'])for r in data.values())for data in (base,matched,solver))==(old,ctrl,new)
 stats[cohort]={}
 for ref,dat in [('base',base),('matched',matched)]:
  z=summary([(r,solver[k])for k,r in dat.items()])
  if ref=='base':assert passed(z)
  stats[cohort][ref]=z
 for dat,trial in [(solver,'bank14'),(matched,'joint')]:
  other=raw(tag,trial)
  assert all(all(r[f]==other[k][f]for f in ('score','input_sha256','output_sha','answer_sha'))for k,r in dat.items())
for k in ('solver.cpp matched.cpp incumbent.cpp direct.cpp gate.md run.py judge.py compare.py cohort.py panel.py evidence.py '
          'hold.py hold-run.sh formal.py formal-run.sh formal_audit.py second_rank.py pair_summary.py manual/rank_exceptions.py '
          'freeze.py exclusions.txt old-ledger.json library/polar_joint.hpp tests/optjoint.cpp tests/polar_joint.cpp '
          'tools/target/release/gen tools/target/release/tester').split()+['build/'+a for a in arms]:
 files[k]=sha(Path(k).read_bytes())
assert files['solver.cpp']=='a040365864109aec4d063f9a13a16b5f5360aca14644517872844eb38d7db958'
assert files['incumbent.cpp']=='266f1260eb064794f039601e4705f46d6ee9ef42ef66036950bc97d317c121df'
assert files['build/base']=='c8b00527d0f4c9a53b76624a8aec3cb8c86a1a53ba4c61f2e182f5d4ded58e37'
from datetime import datetime,timezone
f=dict(complete=True,frozen=True,arm='solver',arms=arms,scope='D==2',panels={'hold-natural':120,'hold-eligible':144,'stress':48,'guard':16},
       source_sha256=files['solver.cpp'],binary_sha256=files['build/solver'],frozen_at=datetime.now(timezone.utc).isoformat(),files=files,dev=stats)
validate(f);p=Path('FREEZE.json');p.write_text(json.dumps(f,indent=2)+'\n')
print(f['frozen_at'],sha(p.read_bytes()),len(files))
