#!/usr/bin/env python3
"""Prepare a no-argument delivery file by changing only the default CLI selection."""
from pathlib import Path
import sys,hashlib
x=Path(sys.argv[1]).read_bytes()
assert hashlib.sha256(x).hexdigest()=='3d4b8fcac6c8722643e51f2bd155e3c1524edea9711ef5cd01fcd226dcffe589'
a=b'const std::string requested=argc==1?"render":argv[1];'
b=b'const std::string requested=argc==1?"k5-portfolio":argv[1];'
assert x.count(a)==1 and x.count(b)==0
Path(sys.argv[2]).write_bytes(x.replace(a,b,1))
