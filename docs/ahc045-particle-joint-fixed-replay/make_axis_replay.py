#!/usr/bin/env python3
from pathlib import Path
import argparse
p=argparse.ArgumentParser()
for n in ('in_cpp','body','out_cpp'):p.add_argument(n,type=Path)
a=p.parse_args()
s=a.in_cpp.read_text()
x='    const certified_mst::Clock::time_point stop='
assert s.count(x)==1
s=s.replace(x,'    certified_mst::Clock::time_point stop=')
x='\nint main() {'
assert s.count(x)==1
s=s.replace(x,'\nint protected_unused_main() {')
a.out_cpp.write_text(s+'\n'+a.body.read_text())

