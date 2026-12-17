from pathlib import Path
import sys
r=Path(__file__).resolve().parent
base,name=sys.argv[1:]
s=(r/(base+'.cpp')).read_text()
def f(a,b):
    global s
    assert s.count(a)==1,a
    s=s.replace(a,b)
f('#ifndef AHC045_UNIT\nint main()', '\n'.join(x for x in (r/'../library/certified_three_cut.hpp').read_text().splitlines() if not x.startswith('#pragma once'))+'\n'+(r/'triple.inc').read_text()+'\n#ifndef AHC045_UNIT\nint main()')
f('    if constexpr(QF_REPART)f.core_q=qf_repart045::apply(model,group,known,final_particles,done,f);',
  '    f.core_q=qf_three045::run(model,group,known,final_particles,done,f);\n    if constexpr(QF_REPART)f.core_q+=qf_repart045::apply(model,group,known,final_particles,done,f);')
q=r/(name+'.cpp')
if q.is_file():assert q.read_text()==s
else:q.write_text(s)
