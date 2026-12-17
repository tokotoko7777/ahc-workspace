#!/usr/bin/env python3
"""Optional no-argv delivery form; only change the frozen CLI default."""
import hashlib,sys
from pathlib import Path

if len(sys.argv)!=3:
    raise SystemExit("usage: make_k4_dual_submission.py k4_dual.cpp submit.cpp")
x=Path(sys.argv[1]).read_bytes()
assert hashlib.sha256(x).hexdigest()=="e39da82cea2b404ab79592d81e0d5c6ee0d35f91cc26f70e4f2a8ab27e628ef6"
a=b'const std::string choice=argc==1?"render":argv[1];'
b=b'const std::string choice=argc==1?"dual-portfolio":argv[1];'
assert x.count(a)==1 and x.count(b)==0
Path(sys.argv[2]).write_bytes(x.replace(a,b,1))
