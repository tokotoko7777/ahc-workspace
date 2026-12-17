#!/usr/bin/env python3
"""Instrument only diagnostic copies; production source hashes must match."""
import re
from pathlib import Path
from hashlib import sha256
header=Path('stage/clock_replay48.hpp').read_text()
for x,n,key in [('render_only',2,'30240bbb08672330d56015de5482fa8b834fe82019cf8e0672ff27024d113756'),
                ('k4_dual',3,'e39da82cea2b404ab79592d81e0d5c6ee0d35f91cc26f70e4f2a8ab27e628ef6')]:
    p=Path('run',x+'.cpp')
    assert sha256(p.read_bytes()).hexdigest()==key
    s,c=re.subn(r'(?:std::)?chrono::steady_clock', '::ReplayClock48',p.read_text())
    assert c==n
    changes=[
      ('const auto schedule_end=deadline-std::chrono::milliseconds(reserve);',
       'const auto schedule_end=deadline-std::chrono::milliseconds(reserve);\n    const int policy_cap_for_diagnostics=ReplayClock48::cap();'),
      ('if(Clock::now()>=schedule_end){stop="deadline-before-policy";return false;}',
       'if(Clock::now()>=schedule_end&&!policy_cap_for_diagnostics){stop="deadline-before-policy";return false;}'),
      ('auto attempt=palette.run(p,mode,schedule_end);',
       '''const bool forced_stop=policy_cap_for_diagnostics&&done==policy_cap_for_diagnostics;
            if(forced_stop)ReplayClock48::anchor(schedule_end);
            const auto cutoff=policy_cap_for_diagnostics&&!forced_stop?Clock::time_point::max():schedule_end;
            auto attempt=palette.run(p,mode,cutoff);''')]
    for old,new in changes:
        assert s.count(old)==1
        s=s.replace(old,new)
    Path('run',x+'-clock.cpp').write_text(header+'\n'+s)
