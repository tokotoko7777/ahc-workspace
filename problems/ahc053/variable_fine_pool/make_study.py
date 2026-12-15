#!/usr/bin/env python3
from pathlib import Path
import sys
p=Path(__file__).resolve().parent
cpp=(p/"incumbent.cpp").read_text()
header=(p/"variable_fine.hpp").read_text().replace("#pragma once\n","")
def replace(a,b):
    global cpp
    assert cpp.count(a)==1,(a,cpp.count(a))
    cpp=cpp.replace(a,b)
replace("int main(){",header+"""
#ifndef AHC053_FINE_ARM
#define AHC053_FINE_ARM 2
#endif
#ifndef AHC053_FINE_LIBRARY_ONLY
int main(){
  const auto limit=fine_pool::Clock::now()+chrono::milliseconds(1630);""")
replace("    for(int stage=0;stage<stretches;++stage){","""    vector<i64> fine_target;
    for(int stage=0;stage<stretches;++stage){
      if(stage==stretches-1)fine_target=remain;""")
replace("    cerr<<\"error=\"<<error<<'\\n';",r'''
    const auto old_error=error;
    const int fine=offset /*FIX*/;
    fine_pool::Search worker(pool.back(),fine_target,old_error);
    auto before=worker.initial(assignment,fine);
    assert(before.error==old_error && before.used==2*m);
    auto warm=worker.common(before,limit);
    auto best=(AHC053_FINE_ARM==0)?warm:worker.improve(warm,limit,AHC053_FINE_ARM==2);
    assert(best.error<=before.error);
    for(int i=0;i<slots;++i)assignment[fine+i]=best.owner[i]+1;
    error=best.error;
#ifdef AHC053_FINE_DIAG
    uint64_t signature=0xcbf29ce484222325ULL;
    for(auto x:warm.owner)signature=(signature^uint64_t(x+1))*0x100000001b3ULL;
    int hist[5]{};
    for(const auto& q:best.pile)++hist[q.n];
    const auto& s=worker.m;
    cerr<<"Pool "<<old_error<<" "<<warm.error<<" "<<signature<<" "<<best.used
        <<" "<<hist[0]<<" "<<hist[1]<<" "<<hist[2]<<" "<<hist[3]<<" "<<hist[4]
        <<" "<<s.pairs<<" "<<s.swaps<<" "<<s.variable_tests<<" "<<s.variable<<" "<<s.grow
        <<" "<<s.shrink<<" "<<s.climb<<" "<<s.kicks<<" "<<s.resets<<" "<<s.peak_used<<"\n";
#endif
    cerr<<"error="<<error<<'\n';'''.replace("offset /*FIX*/","count+(stretches-1)*slots"))
cpp+="\n#endif\n"
Path(sys.argv[1]).write_text(cpp)
