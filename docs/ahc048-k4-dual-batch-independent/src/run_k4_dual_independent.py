#!/usr/bin/env python3
"""Reuse the frozen developed paired evaluator, only remove the fourth arm."""
from pathlib import Path
import hashlib,sys
q=Path(__file__).with_name('run_k4_dual.py')
assert hashlib.sha256(q.read_bytes()).hexdigest()==Path('stage/k4-dual-frozen.sha256').read_text().split('  stage/run_k4_dual.py')[0].split()[-1]
s=q.read_text()
assert len(sys.argv)>=3
which=sys.argv[1];assert which in ('portfolio','q19')
old="modes=[('A','render','render_only'),('B','dual-shadow','k4_dual'),('C','dual19','k4_dual'),('D','dual-portfolio','k4_dual')]"
new=old+'\n'+"modes=modes[:2]+[(modes[3] if %r=='portfolio' else modes[2])]"%which
assert s.count(old)==1
s=s.replace(old,new).replace('modes[i%4:]+modes[:i%4]','modes[i%3:]+modes[:i%3]')
o='assert len(rows)==len(jobs)*4'
assert s.count(o)==1
s=s.replace(o,'assert len(rows)==len(jobs)*3')
del sys.argv[1]
exec(compile(s,str(q),'exec'),{'__name__':'__main__','__file__':str(q)})
