from pathlib import Path
import json,csv,hashlib,shutil,subprocess
from datetime import datetime,timezone
from judge import extras
from evidence import summary,eligible,validate,sha,passed
assert not Path('FREEZE.json').exists()and not Path('gate.json').exists() and not list(Path('dev').iterdir())
source=Path('../high-ford');trials=['dev-A','gap-A','mixed-A','dev-B']
for t in trials:shutil.copyfile(source/'results'/(t+'.csv'),Path('dev-ledger',t+'.csv'))
for p in [*source.glob('checks/audit-A-mixed-A-count.*'),*source.glob('checks/audit-B-dev-B-count.*')]:
 shutil.copyfile(p,Path('checks',p.name))
for t in ('tilt','order','replay','example'):shutil.copyfile(source/'checks'/(t+'.txt'),Path('checks',t+'.txt'))
for t in ('order','replay','tilt'):assert Path('checks',t+'.txt').read_text().startswith('PASS')
def rows(tags,arm):
 out=[]
 for tag in tags:out.extend(r for r in csv.DictReader(Path(tag).open())if r['arm']==arm)
 return out
def query_stats(u,v):
 assert len(u)==len(v)>0
 assert all(x['input_sha256']==y['input_sha256']and x['seed']==y['seed']for x,y in zip(u,v,strict=True))
 return extras(list(zip(u,v)))
def names(tag):return set(r['arm']for r in csv.DictReader(Path(tag).open()))
arms=['base','oldwork','extension','strong','solver']
tagsets={'A':['dev-ledger/'+t+'.csv'for t in trials if t.endswith('A')],'B':['dev-ledger/dev-B.csv']}
dev={};allp={k:[] for k in arms[:-1]};diag={};total=0;align={}
for key,tags in tagsets.items():
 nameset=set().union(*(names(t)for t in tags));stat='results/joined-'+key+'.csv'
 target=rows([stat],'solver');n=len(target);assert n=={'A':60,'B':96}[key]
 assert all(eligible(z)for z in target)
 old=rows(tags,'base')
 elapsed=0
 dev[key]={};diag[key]={};align[key]={}
 for arm in sorted(nameset):
  q=rows(tags,arm);assert len(q)==n;total+=n
  diag[key][arm]=query_stats(old,q)
 for arm in arms[:-1]:
  q=old if arm=='base' else rows([stat],arm)
  dev[key][arm]=query_stats(q,target)
  allp[arm].extend(zip(q,target))
  assert passed(dev[key][arm]),(key,arm,dev[key][arm])
 total+=4*n
 for arm,original in [('extension','release'),('strong','wide'),('solver','auction')]:
  y=rows([stat],arm);x=rows(tags,original)
  z=query_stats(x,y)
  bad=[dict(file=i['file'],before=i['score'],after=j['score'],wall_before=i['wall'],wall_after=j['wall'])for i,j in zip(x,y,strict=True)if i['output_sha']!=j['output_sha']]
  assert all(max(float(r['wall_before']),float(r['wall_after']))>=1.31 for r in bad),bad
  align[key][arm]={'same':z['same'],'n':n,'differing_near_clock':bad}
for k,v in allp.items():
 z=extras(v)
 print(k,z['base'],z['candidate'],z['trim'],z['geo'],z['win'],z['tie'],z['loss'],z['cpu_ratio'],z['distinct_ratio'])
assert total==60*(14+4)+96*(10+4),total
assert any(.8<=extras(allp[v])['cpu_ratio']<=1.2 for v in ('strong','oldwork'))
assert Path('exclusions.txt').read_text().count('\n')==39091
fixed=('solver.cpp incumbent.cpp oldwork.cpp extension.cpp strong.cpp gate.md PLAN.md run.py judge.py cohort.py panel.py evidence.py compare.py '
       'hold.py hold-run.sh formal.py formal-run.sh formal_audit.py second_rank.py pair_summary.py manual/rank_exceptions.py manual/matched_field.py '
       'create.py freeze.py replay.inc exclusions.txt old-ledger.json tools/target/release/gen tools/target/release/tester').split()
for folder in ['tests','library','examples','source','dev-ledger','results','checks']:
 fixed.extend(str(f)for f in sorted(Path(folder).glob('*'))if f.is_file())
fixed+=['build/'+k for k in arms]
h={k:sha(Path(k).read_bytes())for k in fixed}
assert h['incumbent.cpp']=='a040365864109aec4d063f9a13a16b5f5360aca14644517872844eb38d7db958'
assert h['build/base']=='70e6ff48b729eec0020c4313a45894f3bef49a8e5afc46969321eb778e2af619'
t=dict(complete=True,frozen=True,arm='solver',arms=arms,scope='D>=3 and Q>=10*N',panels={'hold-natural':144,'hold-eligible':96,'stress':36,'guard':16},
 source_sha256=h['solver.cpp'],binary_sha256=h['build/solver'],frozen_at=datetime.now(timezone.utc).isoformat(),files=h,dev=dev,diagnostic=diag,
 static_agreement=align,dev_dialogues=total,compiler=subprocess.check_output(['g++','--version']).decode().splitlines()[0])
validate(t)
p=Path('FREEZE.json');p.write_text(json.dumps(t,indent=2)+'\n')
print(t['frozen_at'],t['source_sha256'],t['binary_sha256'],sha(p.read_bytes()),len(h))
