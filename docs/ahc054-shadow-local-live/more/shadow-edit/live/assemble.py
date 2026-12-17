from pathlib import Path
p=Path(__file__).resolve().parent
root=p.parents[2]
source=(root/'more/dual/combined/solver.cpp').read_text().split('#ifndef AHC054_DUAL_MODE')[0]
source=source.replace('#define AHC054_DEADLINE_MS 1010','#define AHC054_DEADLINE_MS 1260')
b=(root/'basis/study.inc').read_text().split('static int study()')[0]
b=b.replace('FastFictional sim;','RouteFictional sim;').replace('auto [u,v,_,__]=b;','const int u=b[0],v=b[1];')
b=b.replace('    void prepare(const Clock::time_point end) {','    bool prepare(const Clock::time_point end) {')
b=b.replace('            assert(score[i]>0);\n        }\n    }','            if(score[i]<=0)return false;\n        }\n        return true;\n    }')
c=(p.parent/'branch.inc').read_text().split('static int study()')[0]
(p/'solver.cpp').write_text(source+b+'}\n'+c+'}\n'+(p/'entry.inc').read_text())
