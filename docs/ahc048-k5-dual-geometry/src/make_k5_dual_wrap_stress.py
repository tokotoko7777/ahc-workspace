#!/usr/bin/env python3
"""Create a dedicated all-colors-wrap fixture without changing the frozen K5 probe."""
import sys
from pathlib import Path
p=Path(sys.argv[1]);s=p.read_text()
old='if(mode==2){w.fill(1);w[i%5]+=q-5;if(i==p.H-1){--w[i%5];++w[(i+1)%5];}}'
new='if(mode==2){w=(q==19?W5{3,3,4,4,5}:W5{3,4,5,6,20});}'
assert s.count(old)==1
Path(sys.argv[2]).write_text(s.replace(old,new,1))
