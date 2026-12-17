#!/usr/bin/env python3
"""Optional delivery helper: only select render when AtCoder supplies no argv."""
from pathlib import Path
import sys,hashlib
if len(sys.argv)!=3:
    raise SystemExit('usage: make_render_submission.py render_only.cpp submit.cpp')
x=Path(sys.argv[1]).read_bytes()
assert hashlib.sha256(x).hexdigest()=='30240bbb08672330d56015de5482fa8b834fe82019cf8e0672ff27024d113756'
line=b'const std::string mode=argc==1?"old":argv[1];'
assert x.count(line)==1
y=x.replace(line,b'const std::string mode=argc==1?"render":argv[1];')
Path(sys.argv[2]).write_bytes(y)
