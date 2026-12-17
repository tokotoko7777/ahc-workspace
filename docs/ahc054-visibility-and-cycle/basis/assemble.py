from pathlib import Path
p=Path(__file__).resolve().parent
base=p.parent
orig=(base/'local/incumbent.cpp').read_text()
entry='int main(){return online54::act(Clock::now());}\n'
assert orig.endswith(entry)
x=orig[:-len(entry)]+(base/'lattice/replay.inc').read_text()+(p/'route.inc').read_text()
s=(p/'study.inc').read_text()
s=s[:s.index('static int study()')]
s=s.replace('    FastFictional sim;', '    RouteFictional sim;')
s=s.replace('    void prepare(const Clock::time_point end) {','    bool prepare(const Clock::time_point end) {')
s=s.replace('            assert(score[i]>0);\n        }\n    }','            if(score[i]<=0)return false;\n        }\n        return true;\n    }')
s=s.replace('auto [u,v,_,__]=b;', 'const int u=b[0],v=b[1];')
(p/'actual.cpp').write_text(x+s+'}\n'+(p/'actual.inc').read_text())
