#!/usr/bin/env python3
"""Make a separate experimental AHC048 solver; frozen K4 and public binaries are untouched."""
import hashlib,sys
from pathlib import Path
orig,h,frag,out=map(Path,sys.argv[1:])
a=orig.read_bytes()
k=h.read_bytes()
assert hashlib.sha256(a).hexdigest()=='e39da82cea2b404ab79592d81e0d5c6ee0d35f91cc26f70e4f2a8ab27e628ef6'
assert hashlib.sha256(k).hexdigest()=='d31d657d63746ed832c7be631f36480c49d80a2c935d8e89e5b13a6f8f035fcf'
s=a.decode()
def change(old,new):
    global s
    assert s.count(old)==1,old
    s=s.replace(old,new,1)
key='} // namespace k4dual48\n\n'
change(key,key+k.decode().removeprefix('#pragma once\n')+frag.read_text()+'\n')
change('    const std::string choice=argc==1?"render":argv[1];',
       '''    const std::string requested=argc==1?"render":argv[1];
    const int k5arm=requested=="k5-shadow"?1:requested=="k5-q19"?2:requested=="k5-portfolio"?3:0;
    const std::string choice=k5arm?"dual-portfolio":requested;''')
key='    long long dose_score=LLONG_MAX,proposed=LLONG_MAX;'
change(key,'''    std::optional<k5pilot48::Both> k5candidate;
    if(k5arm&&s.k==5&&s.t>=k5pilot48::LIMIT)
        k5candidate.emplace(k5pilot48::build(s,start,bool(work)));
'''+key)
key='    if(dose_score<best.absolute){\n        dose.print();'
change(key,'''    if(k5candidate&&k5pilot48::select(*k5candidate,k5arm,std::min(dose_score,best.absolute)))return 0;
'''+key)
out.write_text(s)
