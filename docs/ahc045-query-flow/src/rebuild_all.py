"""Audit-friendly recipe: produce each experiment as its own standalone C++ file."""
import subprocess,sys
from pathlib import Path
r=Path(__file__).resolve().parent
def do(script,*a):
    subprocess.run([sys.executable,r/script,*a],check=True)
do('variants.py')
do('extend.py','reserved_tail','multicuts','QF_V2=1')
do('extend.py','reserved_tail','leaves','QF_V2=0','QF_TAIL=0','QF_CORE=1','QF_CORE_HOLD=24')
do('extend.py','reserved_tail','multileaf','QF_V2=1','QF_TAIL=2','QF_CORE=1','QF_CORE_HOLD=24')
for n,m in [('bounds_early','1'),('bounds_both','2'),('bounds_shadow','3')]:
    do('make_bounds.py','far',n,m)
for n,m in [('focusold','1'),('focusall','2'),('focusshadow','4'),('focuscount','5')]:
    do('make_focus.py','far',n,m)
for n,m in [('recut','1'),('recut_hold','2')]:
    do('make_repart.py','far',n,m)
do('make_triple.py','recut','triple')
do('make_triple.py','recut_hold','triple_hold')
do('make_tile.py','far','tile','0')
do('make_tile.py','far','tile_shadow','1')
