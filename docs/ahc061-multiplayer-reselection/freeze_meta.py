from pathlib import Path
import sys,json,hashlib
h,b,t,out=map(Path,sys.argv[1:])
sha=lambda file:hashlib.sha256(file.read_bytes()).hexdigest()
arms=['old','adapt','strong','shadow','more','candidate']
files='old.cpp adaptive_prior.cpp candidate.cpp generate.py excluded.txt development.txt replay.py bench.py hold_gate.py frozen.sh freeze_meta.py freeze_solver.py v5.cpp relative.py authentic.py FREEZE.md'.split()
v={'arms':arms,'sizes':{'natural':56,'stress':21},'tester':sha(t),'binaries':{k:[sha(b/k)] for k in arms},'inputs':{n:sha(h/n) for n in files}}
if out.exists(): assert json.loads(out.read_text())==v
else: out.write_text(json.dumps(v,indent=2)+'\n')
print('candidate',v['inputs']['candidate.cpp'],'freeze',sha(out))
