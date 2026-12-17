#!/usr/bin/env python3
from pathlib import Path
import hashlib,sys
b=Path(__file__).resolve().parent
orig=(b/'frozen14.cpp').read_text()
assert hashlib.sha256((b/'frozen14.cpp').read_bytes()).hexdigest()=='1f432a4ea38f93610c7210821cf3c3fb48b8e8b4213122a73db5bde7d86541d6'
h=(b/'tight_envelope.hpp').read_text().replace('#pragma once\n','')
inc=(b/'envelope.inc').read_text()
opt=(b/'repair.inc').read_text() if (b/'repair.inc').exists() else ''
loader='\n#ifndef AHC017_NO_MAIN\nint main() {'
assert orig.count(loader)==1
src=orig.replace(loader,'\n'+h+inc+opt+loader)
if opt:
    src=src.replace('int main() {','''int main(int argc,char** argv) {
#ifdef AHC017_STUDY
    if(argc>1)repair17::arm=std::atoi(argv[1]);
#endif''')
    a='        const auto cutoff=end-std::chrono::milliseconds(AHC017_VALID_MS);'
    assert src.count(a)==1
    src=src.replace(a, '''        const auto phase=end-std::chrono::milliseconds(repair17::arm==0?0:AHC017_REPAIR_MS);
        const auto cutoff=phase-std::chrono::milliseconds(AHC017_VALID_MS);''')
    a='        if constexpr(AHC017_ROTATE)res=rot17::guard(g,sources,start,candidate,end,stats);\n        else res=guard_output(g,sources,start,candidate,end,stats);'
    assert src.count(a)==1
    src=src.replace(a,'''        if constexpr(AHC017_ROTATE)res=rot17::guard(g,sources,start,candidate,phase,stats);
        else res=guard_output(g,sources,start,candidate,phase,stats);
        if(repair17::arm>=1&&repair17::arm<=6){
            res=repair17::improve(g,r,xy,res,end-std::chrono::milliseconds(12));
        }''')
if opt:
    marker='    const auto& d=dest17::stats;'
    assert src.count(marker)==1
    src=src.replace(marker,'    repair17::print();\n'+marker)
Path(sys.argv[1]).write_text(src)
