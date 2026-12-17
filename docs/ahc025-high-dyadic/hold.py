"""Invoke under flock -x (one CPU, all arms interleaved)."""
from evidence import *
import os,subprocess,sys,time
from datetime import datetime,timezone
m=json.loads(Path('FREEZE.json').read_bytes());validate(m)
cpu=int(sys.argv[1]);os.sched_setaffinity(0,{cpu})
assert list(os.sched_getaffinity(0))==[cpu]
def run(*a):subprocess.run([sys.executable,*a],check=True)
def mark(action):
 print(action,datetime.now(timezone.utc).isoformat(),os.getloadavg(),flush=True)
mark('hold/start')
for name,count,opt in [('hold-natural',168,'all'),('hold-eligible',96,'eligible')]:
 run('cohort.py',name,str(count),'--region',opt)
for name in ('stress','guard'):run('panel.py',name)
print('distinct cases',check_partition(),flush=True)
for tag in ['hold-natural','hold-eligible','stress','guard']:
 run('run.py',tag,tag,'base',m['control'],m['arm'],'--cpu',str(cpu))
 mark(tag)
run('judge.py')
mark('hold/finish')
