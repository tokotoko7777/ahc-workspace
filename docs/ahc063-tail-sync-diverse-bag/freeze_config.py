from pathlib import Path
import sys
p=Path(__file__).resolve().parent/'candidate.cpp'
s=p.read_text()
for flag,n in [('THIN_SYNC',2),('REPLAY_VIEW',1),('DIVERSE_BAG',1),('SHORTCUT',int('--first-check' in sys.argv))]:
    x=f'#ifndef {flag}\n#define {flag} '
    assert s.count(x)==1
    i=s.index(x)+len(x)
    assert s[i].isdigit() and s[i+1]=='\n'
    s=s[:i]+str(n)+s[i+1:]
p.write_text(s)
