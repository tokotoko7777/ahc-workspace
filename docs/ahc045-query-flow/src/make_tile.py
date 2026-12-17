from pathlib import Path
import sys
r=Path(__file__).resolve().parent
base,name,is_control=sys.argv[1:]
s=(r/(base+'.cpp')).read_text()
def f(a,b):
    global s
    assert s.count(a)==1,a
    s=s.replace(a,b)
f('#pragma GCC optimize("O3")\n','#pragma GCC optimize("O3")\n#define QF_TILE_CONTROL '+is_control+'\n')
inc=(r/'tile.inc').read_text()
if is_control=='1':
    inc=inc.replace('        for(auto& t:bank){','        for(auto& t:bank){\n            if constexpr(QF_TILE_CONTROL)break;')
f('    void run(){\n        initial();',inc+'    void run(){\n        initial();')
f('        while(m.used<warm&&!windows.empty())oldStep();',
  '        tileWarm(m.used+(warm-m.used)*3/5);\n        while(m.used<warm&&!windows.empty())oldStep();')
q=r/(name+'.cpp')
if q.is_file():assert q.read_text()==s
else:q.write_text(s)
