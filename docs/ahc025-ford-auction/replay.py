"""Regenerate a published panel with a local official generator, not for tuning."""
import argparse,csv,subprocess,tempfile,shutil,os
from pathlib import Path
from run import sha
p=argparse.ArgumentParser()
p.add_argument('tag',choices=['A','B','hold-natural','hold-eligible','stress','guard'])
p.add_argument('output',type=Path)
p.add_argument('--cpu',type=int,required=True)
p.add_argument('--build',type=Path,default=Path('scratch-build'));p.add_argument('--tools',type=Path,default=Path('tools'))
a=p.parse_args();os.sched_setaffinity(0,{a.cpu})
dest=a.output.resolve();dest.mkdir(parents=True)
inputs=dest/'dev'/a.tag;inputs.mkdir(parents=True)
table=Path('source',a.tag+'.csv')if a.tag in('A','B')else Path('dev',a.tag,'manifest.csv')
assert table.is_file();shutil.copyfile(table,inputs/'manifest.csv')
rows=list(csv.DictReader(table.open()))
gen=(a.tools/'target/release/gen').resolve();tester=(a.tools/'target/release/tester').resolve()
groups={}
for x in rows:
 k=tuple(x[t]for t in ('N','D','Q'))if a.tag in('stress','guard')else ()
 groups.setdefault(k,[]).append(x)
for k,v in groups.items():
 with tempfile.TemporaryDirectory()as temp:
  y=Path(temp);f=y/'seeds';f.write_text(''.join(x['seed']+'\n'for x in v))
  opt=['--N',k[0],'--D',k[1],'--Q',k[2]]if k else []
  subprocess.run([gen,f,'--dir',y,*opt],check=True)
  for i,x in enumerate(v):
   t=(y/f'{i:04}.txt').read_bytes();assert sha(t)==x['input_sha256']
   (inputs/(x['file']+'.txt')).write_bytes(t)
(dest/'results').mkdir()
(dest/'build').symlink_to(a.build.resolve(),target_is_directory=True)
lock=os.environ.get('AHC_LOCK','/tmp/ahc-matched-benchmark.lock')
subprocess.run(['flock','-x',lock,'python3',Path('run.py').resolve(),a.tag,a.tag,'base','oldwork','extension','strong','solver','--cpu',str(a.cpu),'--tester',tester],cwd=dest,check=True)
