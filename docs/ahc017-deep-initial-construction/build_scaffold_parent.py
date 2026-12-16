#!/usr/bin/env python3
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'engine-frontier-restart.cpp').read_text()
def put(a,b):
 global s
 assert s.count(a)==1,(s.count(a),a)
 s=s.replace(a,b)
put('namespace restart17 {',(p/'scaffold_build.inc').read_text()+'\nnamespace restart17 {')
put('''            start=monotone17::select(g,roots,start,guess,until);''','''            start=monotone17::select(g,roots,start,guess,until);
            if constexpr(AHC017_WARM_SCAFFOLD){
                if(SearchClock::now()+std::chrono::milliseconds(25)<until){
                    auto other=scaffold17::build(r,g,roots,std::min(until-std::chrono::milliseconds(20),
                      SearchClock::now()+std::chrono::milliseconds(190)));
                    if(!other.empty()){
                        if constexpr(AHC017_BUILD_ONLY)start=other;
                        else{
                            const auto tmp=monotone17::stat;
                            monotone17::stat.compare=0;monotone17::stat.new_value=0;monotone17::stat.old_value=0;
                            start=monotone17::select(g,roots,start,other,until);
                            monotone17::stat=tmp;
                        }
                    }
                }
            }''')
put('''    const auto& wr=restart17::stat;''','''    const auto& shs=scaffold17::st;
    std::cerr<<"scaffold_builds="<<shs.builds<<" scaffold_feasible="<<shs.feasible
             <<" scaffold_trees="<<shs.edges<<" scaffold_options="<<shs.opts
             <<" scaffold_empty="<<shs.empty<<" scaffold_bids="<<shs.bids
             <<" scaffold_failed="<<shs.fail<<" scaffold_timeout="<<shs.limit
             <<" scaffold_max_use="<<shs.max_use<<" scaffold_path_sum="<<shs.scaffold_sum
             <<" scaffold_cost="<<shs.cost<<" scaffold_ns="<<shs.ns<<' ';
    const auto& wr=restart17::stat;''')
(p/'engine-scaffold-parent.cpp').write_text(s)
