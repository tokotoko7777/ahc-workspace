import subprocess,sys
from pathlib import Path
here=Path(__file__).resolve().parent
spec={
'base': '',
'split':'',
'far':'QF_PACK=1',
'near':'QF_PACK=2',
'free_tail':'QF_PACK=1 QF_TAIL=2',
'reserved_tail':'QF_PACK=1 QF_TAIL=2 QF_HOLD=20',
'borrow_tail':'QF_PACK=1 QF_TAIL=2 QF_HOLD=2 QF_MOVE=20',
'holdback':'QF_PACK=1 QF_HOLD=20',
'combined':'QF_PACK=2 QF_TAIL=2 QF_HOLD=12 QF_MOVE=12',
}
for name in sys.argv[1:] or spec:
 subprocess.run([sys.executable,here/'configure.py',name,*spec[name].split()],check=True)
