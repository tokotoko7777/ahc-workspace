#!/usr/bin/env python3
"""Seek a third edge specifically around the defective pose of a reverted two-edge swap."""
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'engine-asym21.cpp').read_text()
def put(a,b):
 global s
 assert s.count(a)==1,(a,s.count(a))
 s=s.replace(a,b)
key='namespace floor17 {\nstruct Floor'
put(key,(p/'continuation21.inc').read_text()+'\n'+key)
put('''    auto attempt=[&](const Proposal& seed){''','''    auto attempt=[&](const Proposal& seed,bool full){''')
put('''        const auto edits=asym21::offer(dual,r,g,guide,index,load,x,seed,branch,cuts);''','''        bundle17::Set edits;
        if constexpr(AHC017_B21==5||AHC017_B21==6)
            edits=barrier21::suggest(dual,g,sites,sys,cache,patch,index,load,r.k,x,seed,branch,full,stats.update,stop);
        else edits=asym21::offer(dual,r,g,guide,index,load,x,seed,branch,cuts);''')
put('''std::chrono::milliseconds(8)<stop)attempt(p);''','''std::chrono::milliseconds(8)<stop)attempt(p,!abort&&ok);''')
put('''    const auto& as=asym21::prof;''','''    const auto& bs=barrier21::count;
    std::cerr<<"cont_visit="<<bs.visited<<" cont_no="<<bs.infeasible<<" cont_q="<<bs.queried
             <<" cont_offer="<<bs.offered<<" cont_patches="<<bs.used_full<<' ';
    const auto& as=asym21::prof;''')
(p/'engine-continuation21.cpp').write_text(s)
