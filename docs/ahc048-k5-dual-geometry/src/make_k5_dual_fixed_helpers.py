#!/usr/bin/env python3
"""Extract unmodified functions shipped in the 111-equivalent formal solver."""
import hashlib,sys
from pathlib import Path
a=Path(sys.argv[1]).read_bytes()
assert hashlib.sha256(a).hexdigest()=='e39da82cea2b404ab79592d81e0d5c6ee0d35f91cc26f70e4f2a8ab27e628ef6'
s=a.decode()
def get(a,b):
    i=s.index(a);j=s.index(b,i)
    return s[i:j]
a=get('namespace ahc {','} // namespace ahc')+'} // namespace ahc\n'
t=get('namespace tetra48 {','} // namespace tetra48')+'} // namespace tetra48\n'
# Only geometry, not the unrelated single-lane emit function from pathdose48.
p=get('namespace pathdose48 {','template<class Plate>\nvoid emit(Plate& p,const strip48::Size')+'} // namespace pathdose48\n'
c=get('namespace path_cross48 {','} // namespace path_cross48')+'} // namespace path_cross48\n'
k=get('namespace k4dual48 {','struct Pick{')
f=get('constexpr int sufficient(int h,int k)','template<class Solver>\nBuild construct(')
Path(sys.argv[2]).write_text(a+t+p+c+k+f+'} // namespace k4dual48\n')
