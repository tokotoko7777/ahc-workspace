"""Only a *control* knows its paired prefix length, never IDs, replies or true coordinates."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parent.parent
p=root/'src'/(sys.argv[1]+'.cpp')
s=p.read_text()
q='''    const auto max_time=std::min(m.stop-std::chrono::milliseconds(1250),begin+std::chrono::milliseconds(45));'''
assert s.count(q)==1
s=s.replace(q,'''    // Experiment-only exposure control. All work stays under the global clock.
    const auto max_time=m.stop-std::chrono::milliseconds(1250);''')
q='''    const auto u=iq045::plan<IQ_PLAN>(m,coarse,cap,out.seen,begin,max_time,'''
assert s.count(q)==1
s=s.replace(q,'''    const char* text=std::getenv("AHC045_MATCHED_EARLY");assert(text);
    const int count=std::atoi(text);assert(0<=count&&count<=cap);
    const auto u=iq045::plan<IQ_PLAN>(m,coarse,count,out.seen,begin,max_time,''')
s=s.replace('#pragma GCC optimize("O3")','#pragma GCC optimize("O3")\n#include <cstdlib>\n#define IR_EARLY 2')
dest=root/'src'/(sys.argv[2]+'.cpp')
if dest.is_file():assert dest.read_text()==s
else:dest.write_text(s)
