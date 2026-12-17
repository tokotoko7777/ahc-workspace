"""Replay a published panel from its manifest. Never used to select a new solver."""
from pathlib import Path
import argparse,csv,fcntl,os,tempfile,subprocess
from run import sha,test
p=argparse.ArgumentParser();p.add_argument('panel',choices=['A','B','hold-natural','hold-eligible','stress','guard'])
p.add_argument('output',type=Path);p.add_argument('--cpu',type=int,default=8);a=p.parse_args()
src=Path('evidence/manifest',a.panel+'.csv')
if not src.exists():src=Path('dev',a.panel,'manifest.csv')
rows=list(csv.DictReader(src.open()));a.output.mkdir()
gen=Path('tools/target/release/gen');judge=Path('tools/target/release/tester')
os.sched_setaffinity(0,{a.cpu})
with open(os.environ.get('AHC_LOCK','/tmp/ahc-matched-benchmark.lock'),'a')as lock:
 fcntl.flock(lock.fileno(),fcntl.LOCK_EX)
 with (a.output/'measure.csv').open('x')as f:
  wr=None;arms=['incumbent','oldwork','solver'];total={k:0 for k in arms}
  for i,x in enumerate(rows):
   with tempfile.TemporaryDirectory()as sub:
    seed=Path(sub)/'seed';seed.write_text(x['seed']+'\n')
    cmd=[gen,seed,'--dir',sub]
    if a.panel in ('guard','stress'):
     for v in ('N','D','Q'):cmd+=['--'+v,x[v]]
    subprocess.run(cmd,check=True)
    inp=Path(sub,'0000.txt').read_bytes();assert sha(inp)==x['input_sha256']
   for j,arm in enumerate(arms[i%3:]+arms[:i%3]):
    info,trace,log=test(str(judge),'build/'+arm,inp);total[arm]+=info['score']
    rec=dict(**x,arm=arm,order=j,**info)
    if wr is None:wr=csv.DictWriter(f,fieldnames=rec,lineterminator='\n');wr.writeheader()
    wr.writerow(rec);f.flush()
    (a.output/(x['file']+'-'+arm+'.txt')).write_bytes(trace)
 print('OK',a.panel,len(rows),total)
