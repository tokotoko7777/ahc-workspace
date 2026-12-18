from pathlib import Path
import hashlib
h=Path('src/monotone_stock_scan.hpp').read_text().removeprefix('#pragma once\n')
cases=[
 (Path('src/season_projection.cpp'),Path('src/season_scan.cpp'),False),
 (Path('pub/candidate_reroute_v1.cpp'),Path('src/integration_stock_scan.cpp'),True),
]
for i,o,b in cases:
 s=i.read_text()
 def x(a,b):
    global s
    assert s.count(a)==1,a
    s=s.replace(a,b)
 if b:x('namespace season23 {',h+'\nnamespace season23 {')
 else:x('using namespace std;',h+'\nusing namespace std;')
 x('int stock[Q][Q]{},slot[Q][Q]{},value[Q]{};',
   'int stock[Q][Q]{},value[Q]{};\n    uint16_t slot[Q][Q]{};\n    monotone_stock::Scan<Q> stockPrefix[Q];')
 x('for(auto [s,d]:g.crops)++stock[d][s];',
   'for(auto [s,d]:g.crops)++stock[d][s];\n        for(int d=1;d<=g.t;++d)stockPrefix[d].load(d,stock[d]);')
 x('slot[d][p]+=delta;\n        assert(slot[d][p]>=0);',
   'int changed=int(slot[d][p])+delta;\n        assert(0<=changed&&changed<=g.n-1);\n        slot[d][p]=changed;')
 a=s.index('    int endingValue(int d)const{')
 z=s.index('    int refresh(){',a)
 s=s[:a]+'''    int endingValue(int d)const{
        return stockPrefix[d].value(d,stock[d],slot[d],g.n-1);
    }
'''+s[z:]
 o.write_text(s)
 print(o,hashlib.sha256(o.read_bytes()).hexdigest())
