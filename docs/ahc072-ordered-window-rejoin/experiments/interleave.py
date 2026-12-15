#!/usr/bin/env python3
from pathlib import Path
import sys
p=Path(__file__).resolve().parent
s=Path(sys.argv[1]).read_text()
def r(a,b):
 global s
 assert s.count(a)==1,a
 s=s.replace(a,b)
r('  int park_tried=', '  int interleave_trials=0,interleave_relaxed=0,interleave_rides=0,interleave_keep=0,interleave_gain=0;\n  int park_tried=')
r('  vector<Move> stitch(span',''+(p/'interleave.inc').read_text()+'  vector<Move> stitch(span')
r('       auto quite=park_neighbor(before,after,a,lo,hi,old,best.gain,min(end,Clock::now()+chrono::microseconds(1200)),st);','       auto quite=interleaved(before,after,a,lo,hi,old,best.gain,min(end,Clock::now()+chrono::microseconds(2800)),st);')
r('            if(decision.partial==4)', '            if(decision.partial==5){++st.interleave_keep;st.interleave_gain+=gain;}\n            if(decision.partial==4)')
r('      <<" park_tried=', '      <<" interleave_trials="<<st.interleave_trials<<" interleave_relaxed="<<st.interleave_relaxed<< " interleave_rides="<<st.interleave_rides<<" interleave_keep="<<st.interleave_keep<<" interleave_gain="<<st.interleave_gain\n      <<" park_tried=')
Path(sys.argv[2]).write_text(s)
