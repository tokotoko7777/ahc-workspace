#!/usr/bin/env python3
"""Diagnostic clock copies, no forced-policy stop, frozen live and formal binaries untouched."""
from pathlib import Path
from hashlib import sha256
import re
header=Path('stage/clock_replay48.hpp').read_text()
for f,k,expected in [('k4_dual',3,'e39da82cea2b404ab79592d81e0d5c6ee0d35f91cc26f70e4f2a8ab27e628ef6'),
                     ('k5_live_pilot',4,'3d4b8fcac6c8722643e51f2bd155e3c1524edea9711ef5cd01fcd226dcffe589')]:
    inp=Path('run',f+'.cpp')
    a=inp.read_bytes();assert sha256(a).hexdigest()==expected
    b,n=re.subn(r'(?:std::)?chrono::steady_clock', '::ReplayClock48',a.decode())
    assert n==k
    Path('run',f+'-smallind-clock.cpp').write_text(header+'\n'+b)
