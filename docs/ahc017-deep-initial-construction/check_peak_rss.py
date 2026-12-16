#!/usr/bin/env python3
"""Maximum measured RSS in isolated subprocesses on generated high N×D inputs."""
import hashlib,json,resource,subprocess,sys,time
from pathlib import Path
if sys.argv[1]=='child':
 exe=Path(sys.argv[2]);case=Path(sys.argv[3]);t=time.monotonic()
 z=subprocess.run(['taskset','-c',sys.argv[4],str(exe)],input=case.read_bytes(),capture_output=True,check=True)
 print(json.dumps(dict(wall=time.monotonic()-t,peak_kib=resource.getrusage(resource.RUSAGE_CHILDREN).ru_maxrss,
  input_sha=hashlib.sha256(case.read_bytes()).hexdigest(),output_sha=hashlib.sha256(z.stdout).hexdigest())))
else:
 root=Path(sys.argv[1]);exe=Path(sys.argv[2]).resolve();core=sys.argv[3]
 rows=[]
 for tag in ('holdout','stress'):
  p=root/'run'/tag
  data=json.loads((p/'manifest.json').read_text())
  for c in sorted(data,key=lambda q:(q['N']*q['D'],q['M']),reverse=True)[:2]:
   case=p/'in'/(c['file']+'.txt')
   q=json.loads(subprocess.check_output([sys.executable,__file__,'child',exe,case,core],text=True))
   assert q['input_sha']==c['input_sha']
   rows.append(dict(tag=tag,N=c['N'],D=c['D'],M=c['M'],**q))
 print(json.dumps(rows,indent=2))
