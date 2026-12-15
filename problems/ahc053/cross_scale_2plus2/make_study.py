#!/usr/bin/env python3
from pathlib import Path
import sys
root=Path(__file__).resolve().parent
cpp=(root/"prior.cpp").read_text()
ext=(root/"cross_scale.hpp").read_text().replace('#pragma once\n','')
a="#ifndef AHC053_FINE_ARM"
assert cpp.count(a)==1
cpp=cpp.replace(a,ext+"""
#ifndef AHC053_CROSS_ARM
#define AHC053_CROSS_ARM 2
#endif
"""+a)
a=cpp.index("    auto warm=worker.common(before,limit);")
b=cpp.index('    cerr<<"error="<<error',a)
cpp=cpp[:a]+r'''    const int middle_off=count+(stretches-2)*slots;
    const auto mid=cross_scale::recover_mid(pool[stretches-2],assignment,middle_off);
    int warmed=0;
    const auto first=worker.common(before,limit);
    auto warm=cross_scale::shared(worker,first,limit,7000,warmed);
    cross_scale::Cross cross(worker,fine_target,pool[stretches-2],mid);
    cross_scale::Answer final{warm,mid};
    if(AHC053_CROSS_ARM==1) final.fine=worker.improve(warm,limit,true);
    if(AHC053_CROSS_ARM==2) final=cross.explore(warm,mid,limit);
    if(AHC053_CROSS_ARM==3) final=cross.only(warm,mid,limit);
    assert(final.fine.error<=warm.error);
    i64 actual=0;
    for(int j=0;j<m;++j)actual+=abs(cross.combined[j]-final.middle.pile[j].sum-final.fine.pile[j].sum);
    assert(actual==final.fine.error);
    for(int i=0;i<slots;++i){
      assignment[middle_off+i]=final.middle.owner[i]+1;
      assignment[fine+i]=final.fine.owner[i]+1;
    }
    error=final.fine.error;
#ifdef AHC053_CROSS_DIAG
    uint64_t warmlo=0xcbf29ce484222325ULL,warmhi=warmlo;
    for(int x:mid.owner)warmlo=(warmlo^uint64_t(x+1))*0x100000001b3ULL;
    for(int x:warm.owner)warmhi=(warmhi^uint64_t(x+1))*0x100000001b3ULL;
    const auto& cm=cross.met;const auto& fm=worker.m;
    cerr<<"Cross "<<old_error<<" "<<first.error<<" "<<warm.error<<" "<<warmlo<<" "<<warmhi<<" "<<warmed
        <<" "<<final.fine.used<<" "<<cm.attempts<<" "<<cm.accepted<<" "<<cm.penult<<" "<<cm.both
        <<" "<<cm.beyond<<" "<<cm.scans<<" "<<cm.cache_hits<<" "<<cm.list_builds<<" "<<cm.resets
        <<" "<<cm.sum_gain<<" "<<cm.beyond_gain<<" "<<fm.pairs<<" "<<fm.variable_tests<<"\n";
#endif
'''+cpp[b:]
Path(sys.argv[1]).write_text(cpp)
