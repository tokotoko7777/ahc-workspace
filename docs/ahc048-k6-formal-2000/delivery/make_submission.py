#!/usr/bin/env python3
"""Change the default CLI text only; source remains an independent single translation unit."""
from pathlib import Path
import sys
a,b=map(Path,sys.argv[1:3])
x=a.read_bytes()
old=b'const std::string requested=argc==1?"render":argv[1];'
new=b'const std::string requested=argc==1?"k6-portfolio":argv[1];'
assert x.count(old)==1 and new not in x and not b.exists()
with b.open('xb') as f:f.write(x.replace(old,new))
