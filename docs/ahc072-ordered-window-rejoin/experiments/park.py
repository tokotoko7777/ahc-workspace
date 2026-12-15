#!/usr/bin/env python3
from pathlib import Path
import sys
p=Path(__file__).resolve().parent
s=Path(sys.argv[1]).read_text()
def r(a,b):
 global s
 assert s.count(a)==1,a
 s=s.replace(a,b)
r('  int tree_trials=', '  int park_tried=0,park_rides=0,park_wins=0,park_gain=0;\n  int tree_trials=')
r('  vector<Move> stitch(span',''+(p/'park.inc').read_text()+'  vector<Move> stitch(span')
r('    if constexpr(CARGO_BEAM){', '''    if(Clock::now()<end){
       auto quite=park_neighbor(before,after,a,lo,hi,old,best.gain,min(end,Clock::now()+chrono::microseconds(1200)),st);
       if(quite.gain>best.gain)best=move(quite);
    }
    if constexpr(CARGO_BEAM){''')
r('            if(decision.partial==3)', '            if(decision.partial==4){++st.park_wins;st.park_gain+=gain;}\n            if(decision.partial==3)')
r('      <<" tree_trials=', '      <<" park_tried="<<st.park_tried<<" park_rides="<<st.park_rides<<" park_wins="<<st.park_wins<<" park_gain="<<st.park_gain\n      <<" tree_trials=')
Path(sys.argv[2]).write_text(s)
