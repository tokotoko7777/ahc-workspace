#!/usr/bin/env python3
from pathlib import Path
import argparse
p=argparse.ArgumentParser();p.add_argument('base',type=Path);p.add_argument('out',type=Path)
a=p.parse_args();s=a.base.read_text();h=Path(__file__).resolve().parent/'library/phase_boundary_stream.hpp'
i=s.index('namespace ahc_phase {')
j=s.index('\n}',s.index('    int allClosedAlready()const{return fixedClosed;}',i)+len('    int allClosedAlready()const{return fixedClosed;}'))
assert s[j:j+4]=='\n};\n'
assert s[j+4:j+6]=='}\n'
j+=6
header=h.read_text().replace('#pragma once\n','',1).replace('namespace ahc_phase_stream {','namespace ahc_phase {',1)
a.out.write_text(s[:i]+header+'\n'+s[j:])
