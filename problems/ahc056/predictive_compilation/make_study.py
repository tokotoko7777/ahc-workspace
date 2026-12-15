#!/usr/bin/env python3
from pathlib import Path
import sys
here=Path(__file__).resolve().parent
old=(here/'prior.cpp').read_text()
p=old.split('int main(){',1)[0]
assert '#pragma GCC optimize("O3")' in p and 'struct Problem' in p
ext=(here/'extension.inc').read_text()
for flag,mode in (('--fast-prior',-1),('--ties',0),('--fixed',4)):
    if flag in sys.argv[1:]:
        assert '#define AHC056_MODE 5 ' in ext
        ext=ext.replace('#define AHC056_MODE 5 ',f'#define AHC056_MODE {mode} ',1)
print(p+'\nnamespace {\n'+ext+'\n}\nint main(){return solve056(Clock::now());}')
