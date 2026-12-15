#!/usr/bin/env python3
from pathlib import Path
import sys
p=Path(__file__).resolve().parent
s=Path(sys.argv[1]).read_text()
a='  struct ShapeCost {'
assert s.count(a)==1
Path(sys.argv[2]).write_text(s.replace(a,(p/'cluster.inc').read_text()+a))
