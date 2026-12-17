from pathlib import Path
import sys
s=Path(sys.argv[1]).read_text()
h=Path(__file__).resolve().parent
sel='\n#ifndef AHC017_NO_MAIN\nint main'
assert s.count(sel)==1
s=s.replace(sel,'\n'+(h/'pair_partition.hpp').read_text().replace('#pragma once\n','')+(h/'triangle.inc').read_text()+sel)
sel='            res=repair17::improve(g,r,xy,res,end-std::chrono::milliseconds(12));\n        }'
assert s.count(sel)==1
s=s.replace(sel,sel+'''
        else if(repair17::arm>=7 && repair17::arm<=10)
            res=triangle17::improve(g,r,xy,std::move(res),end-std::chrono::milliseconds(12),repair17::arm);
''')
Path(sys.argv[2]).write_text(s)
