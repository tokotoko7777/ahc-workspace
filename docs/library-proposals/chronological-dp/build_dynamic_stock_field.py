from pathlib import Path
import hashlib
s=Path('src/season_skyline_field.cpp').read_text()
def x(a,b):
 global s
 assert s.count(a)==1,a
 s=s.replace(a,b)
header=Path('src/monotone_stock_dynamic.hpp').read_text().removeprefix('#pragma once\n')
x('using namespace std;',header+'\nusing namespace std;')
x('    bool virtualField=false,skylineField=false;',
   '    array<monotone_stock_dynamic::Row<Q>,Q> dyn;\n    bool virtualField=false,skylineField=false,dynamicStock=false;\n    uint64_t dynEdits=0,fullBuilds=0;')
x('bool fast=false,bool sky=false):','bool fast=false,bool sky=false,bool dynamic=false):')
x('virtualField=fast;skylineField=fast&&sky;', 'virtualField=fast;skylineField=fast&&sky;')
x('''        if(virtualField)for(int d=1;d<=g.t;++d){const int x=missed[d].build(d,stock[d],slots[d]);assert(x==value[d]);}''',
'''        dynamicStock=virtualField&&dynamic;
        if(virtualField)for(int d=1;d<=g.t;++d){
            const int x=dynamicStock?dyn[d].build(d,stock[d],slots[d]):missed[d].build(d,stock[d],slots[d]);
            assert(x==value[d]);
        }''')
x('''        assert(slots[d][left]>=0);
        if(!dirty[d])''','''        assert(slots[d][left]>=0);
        if(dynamicStock){dyn[d].change(left,x);++dynEdits;}
        if(!dirty[d])''')
x('''            const int d=touch[i],ans=virtualField?missed[d].build(d,stock[d],slots[d]):row(d,slots[d]);''',
'''            const int d=touch[i];
            const int ans=dynamicStock?dyn[d].value():virtualField?missed[d].build(d,stock[d],slots[d]):row(d,slots[d]);
            fullBuilds+=!dynamicStock;''')
x('''                const int s=missed[d].lost_date(p);''','''                const int s=dynamicStock?dyn[d].lost_date(p):missed[d].lost_date(p);''')
x('''                const auto b=sky.best([&](int p){return missed[d].benefit(d,p,s)*Q;},&skyPredCalls);''',
'''                const auto b=sky.best([&](int p){return (dynamicStock?dyn[d].benefit(p,s):missed[d].benefit(d,p,s))*Q;},&skyPredCalls);''')
x('''                    const int a=value[p]+missed[d].benefit(d,p,s)*Q-!fixed;''',
'''                    const int a=value[p]+(dynamicStock?dyn[d].benefit(p,s):missed[d].benefit(d,p,s))*Q-!fixed;''')
x('<<" skyline_pre_prune="<<skyRecords','<<" skyline_pre_prune="<<skyRecords<<" dyn_edits="<<dynEdits<<" full_row_builds="<<fullBuilds')
x('ConnectedPhases live(s.s,mode==1,argc>4&&stoi(argv[4])!=0);',
  'ConnectedPhases live(s.s,mode==1,argc>4&&stoi(argv[4])!=0,argc>5&&stoi(argv[5])!=0);')
o=Path('src/season_dynamic_stock_field.cpp');o.write_text(s)
print(o,hashlib.sha256(o.read_bytes()).hexdigest())
