#!/usr/bin/env python3
"""One observer insertion in the frozen old implementation. No estimator logic."""
import hashlib,sys
from pathlib import Path
def main():
    old,tail,out=map(Path,sys.argv[1:4]);d=old.read_bytes()
    assert hashlib.sha256(d).hexdigest()=='1f432a4ea38f93610c7210821cf3c3fb48b8e8b4213122a73db5bde7d86541d6'
    s=d.decode()
    hook='namespace floor17 {\nstruct Floor'
    site='            I64 rebuild=0.;\n            for(int i=0;i<n;++i){'
    assert s.count(hook)==s.count(site)==1
    s=s.replace(hook,'void study_snapshot(const std::vector<int>&,const Sites&,const Sites&,int);\n'+hook)
    s=s.replace(site,'            study_snapshot(x, initial_sites, next, stats.proposals);\n            return x;\n'+site)
    with out.open('x') as f:
        f.write('#define AHC017_NO_MAIN\n#define AHC017_FIXED_PROPOSALS 2048\n')
        f.write(s);f.write(tail.read_text());f.write('\n')
if __name__=='__main__':main()
