#!/usr/bin/env python3
"""Run the new receiver arm with the previous distinct monotone-order construction parent."""
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'engine-frontier-live.cpp').read_text()
r=(p/'engine-restarts.cpp').read_text()
def put(a,b):
 global s 
 assert s.count(a)==1,(s.count(a),a)
 s=s.replace(a,b)
a=r.index('#ifndef AHC017_WARM_RESTARTS');b=r.index('namespace monotone17 {',a)
put('namespace monotone17 {',r[a:b]+'namespace monotone17 {')
put('std::vector<int> build(const Roads& r,const Graph& g,const Sites& samples,TP until){',
    'std::vector<int> build(const Roads& r,const Graph& g,const Sites& samples,TP until,int attempt=0){')
a=r.index('    if constexpr(AHC017_WARM_RESTARTS)if(attempt)')
b=r.index('    std::array<std::array<::Patch,nr>,2> patches{};',a)
put('    std::array<std::array<::Patch,nr>,2> patches{};',r[a:b]+'    std::array<std::array<::Patch,nr>,2> patches{};')
a=r.index('            if constexpr(AHC017_WARM_RESTARTS)for(int rep=1;')
b=r.index('        }\n    }\n    std::vector<int> res=start;',a)
put('            start=monotone17::select(g,roots,start,guess,until);',
    '            start=monotone17::select(g,roots,start,guess,until);\n'+r[a:b].rstrip())
put('    const auto& live=share17::broadlive17::st;', '''    const auto& wr=restart17::stat;
    std::cerr<<"restart_tried="<<wr.tried<<" restart_built="<<wr.built<<" restart_accepted="<<wr.accepted
             <<" restart_compared="<<wr.root_compares<<" restart_gain="<<wr.gain<<' ';
    const auto& live=share17::broadlive17::st;''')
(p/'engine-frontier-restart.cpp').write_text(s)
