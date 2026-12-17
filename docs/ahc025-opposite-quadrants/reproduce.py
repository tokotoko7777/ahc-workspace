"""Regenerate all program files in a fresh directory, then test them once."""
import argparse,os,shutil,hashlib,csv,tempfile,subprocess
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument('out',type=Path)
p.add_argument('--base',type=Path,default=Path('../ahc025-ford-auction/solver.cpp'))
p.add_argument('--tools',type=Path,default=Path('tools'))
p.add_argument('--cpu',type=int,required=True)
a=p.parse_args();assert a.cpu>=0
os.sched_setaffinity(0,{a.cpu})
out=a.out.resolve();out.mkdir(parents=True)
d=out/'perf';d.mkdir()
base=out/'ford-gate';base.mkdir()
sha=lambda b:hashlib.sha256(b).hexdigest()
h=sha(a.base.read_bytes());assert h=='9fe9db66d9043306314132781a10b39d702de7d168d9baa2625c7a5e7e8b091f'
shutil.copyfile(a.base,base/'solver.cpp')
for sub in ('build','dev','results','checks','tests','library','examples'):(d/sub).mkdir()
for file in ('generate.py','run.py','fixed.py','counter.py','audit.py','tests/bench.cpp','library/opposite-quadrants.hpp','examples/quadrants.cpp'):
 shutil.copyfile(file,d/file)
(d/'tools').symlink_to(a.tools.resolve(),target_is_directory=True)
assert (d/'tools/target/release/tester').is_file()
def run(*cmd):subprocess.run(cmd,cwd=d,check=True)
def cc(src,dst):run('g++','-std=gnu++23',src,'-o','build/'+dst)
run('python3','-B','generate.py')
cc('../ford-gate/solver.cpp','base')
for arm in ('pair','risk','speed'):
 expected=[x.split()[0] for x in Path('checks/prepare.txt').read_text().splitlines()if x.endswith(' ./'+arm+'.cpp')]
 assert expected==[sha((d/(arm+'.cpp')).read_bytes())]
 cc(arm+'.cpp',arm)
cc('tests/bench.cpp','bench')
cc('examples/quadrants.cpp','demo');run('build/demo')
for panel in ('unit-control','speed-A'):
 folder=d/'dev'/panel;folder.mkdir()
 table=Path('dev',panel,'manifest.csv')
 shutil.copyfile(table,folder/'manifest.csv')
 cases=list(csv.DictReader(table.open()))
 with tempfile.TemporaryDirectory()as t:
  seeds=Path(t,'seeds');seeds.write_text(''.join(r['seed']+'\n'for r in cases))
  run('tools/target/release/gen',seeds,'--dir',t)
  for i,r in enumerate(cases):
   b=Path(t,f'{i:04}.txt').read_bytes()
   assert sha(b)==r['input_sha256']
   (folder/(r['file']+'.txt')).write_bytes(b)
run('python3','-B','fixed.py');run('python3','-B','counter.py')
lock=os.environ.get('AHC_LOCK','/tmp/ahc-matched-benchmark.lock')
run('flock','-x',lock,'build/bench')
run('flock','-x',lock,'python3','-B','run.py','speed-A','speed-A','base','pair','risk','speed','--cpu',str(a.cpu),'--repeat','2')
run('python3','-B','audit.py')
