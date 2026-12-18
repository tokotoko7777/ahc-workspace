from pathlib import Path
import sys
src=Path(sys.argv[1]).read_text()
start='    const auto start=std::chrono::steady_clock::now();'
finish='    const auto s=p.land(p.s);'
call='        int a=p.choose(t,p.mode?deadline:end);'
assert src.count(start)==src.count(finish)==src.count(call)==1
src='#include <ctime>\n'+src.replace(start, '    const auto self_cpu_start=std::clock();\n'+start)
src=src.replace(call,'''        // Fixed-work microbenchmark: a common global cap prevents a
        // scheduler pause on one individual turn from changing work.
        // The production arm is unchanged and keeps the per-turn limit.
        (void)deadline;
        int a=p.choose(t,end);''')
src=src.replace(finish,'''    if(trace)std::cerr<<"Self "<<std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count()
       <<' '<<double(std::clock()-self_cpu_start)/CLOCKS_PER_SEC<<'\\n';
'''+finish)
Path(sys.argv[2]).write_text(src)
