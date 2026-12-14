#!/usr/bin/env python3
from pathlib import Path
import sys
base=Path(sys.argv[1]).read_text()
add=Path(sys.argv[2]).read_text()
def rep(a,b):
    global base
    if base.count(a)!=1: raise ValueError(f"wrong anchor: {a}: {base.count(a)}")
    base=base.replace(a,b)
rep('    int loc[M],blank,stamp=0;',
    '    int loc[M],home[M],blank,stamp=0;\n    long long flex_switches=0,flex_parities=0;')
rep('        for(int i=0;i<m;++i){live[i]=i;loc[i]=i;locked[i]=false;}',
    '        for(int i=0;i<m;++i){live[i]=i;loc[i]=i;locked[i]=false;home[want[i]]=i;}')
rep('    Status finish(){',add+'    Status finish(){')
rep('        if(a.lb>g.t)return DISTANCE_BUDGET;',
    '        if(way<2&&a.lb>g.t)return DISTANCE_BUDGET;')
rep('        auto place2=[&](int r,int c,int r2,int c2){return place(pos(r,c),pos(r2,c2),order);};',
'''        auto fixing=[&](int first,int second){
            return way<2?place(first,second,order):place_flexible(first,second,order);
        };
        auto place2=[&](int r,int c,int r2,int c2){return fixing(pos(r,c),pos(r2,c2));};''')
rep('                Status s=place(pos(r,c),-1,order);if(s!=OK)return s;',
    '                Status s=fixing(pos(r,c),-1);if(s!=OK)return s;')
rep('    int lower=(1<<29),min_full_moves=-1;',
    '    int lower=(1<<29),min_full_moves=-1;\n    long long flex_switches=0,flex_parities=0;')
rep('        for(int way=0;way<2&&Clock::now()<end;++way)for(const auto& s:samples){',
'''        // Preserve both ordinary schedules on the best candidate if time
        // permits, then spend the remaining equal budget on both new modes.
        vector<pair<int,int>> plan;
        if(!samples.empty()){
            plan.emplace_back(0,0);plan.emplace_back(1,0);
        }
        for(int way=2;way<4;++way)for(int j=0;j<int(samples.size());++j)plan.emplace_back(way,j);
        for(auto [way,j]:plan){
            const auto& s=samples[j];''')
rep('            if(b.tree==g.tail && min_full_moves>=0 && s.a.lb>=min_full_moves)continue;',
    '            if(way<2 && b.tree==g.tail && min_full_moves>=0 && s.a.lb>=min_full_moves)continue;')
rep('            best.improve(g,b.tree,restore.path);\n        }\n    }',
    '            best.improve(g,b.tree,restore.path);\n        }\n        flex_switches=restore.flex_switches;flex_parities=restore.flex_parities;\n    }')
rep('        <<",\\"target_ms\\":"<<fixed',
    '        <<",\\"flex_switches\\":"<<flex_switches<<",\\"flex_parities\\":"<<flex_parities\n        <<",\\"target_ms\\":"<<fixed')
sys.stdout.write(base)
