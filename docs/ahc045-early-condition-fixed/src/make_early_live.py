#!/usr/bin/env python3
from pathlib import Path
r=Path(__file__).resolve().parent.parent
o=(r/'src/incumbent.cpp').read_text()
a=(r/'fastlibrary/integer-distance-axis-domain.hpp').read_text()
b=(r/'fastlibrary/conditional-ordinal-coordinate.hpp').read_text()
a=a.replace('#pragma once\n','')
b=b.replace('#pragma once\n','').replace('#include "integer-distance-axis-domain.hpp"\n','')
b='#include <chrono>\n'+b
b=b.replace('singleton=0,before_bad=','singleton=0,performed=0,before_bad=')
b=b.replace('std::uint64_t seed,bool prune)const{','''std::uint64_t seed,bool prune,
                   std::chrono::steady_clock::time_point cap=std::chrono::steady_clock::time_point::max())const{''')
b=b.replace('        for(int k=0;k<moves;++k){\n', '''        for(int k=0;k<moves;++k){
            if(k%32==0&&cap!=std::chrono::steady_clock::time_point::max()&&
               std::chrono::steady_clock::now()>=cap)break;
            ++result.performed;
''')
s=(r/'src/early-condition-study.cpp').read_text()
p=s.index('void latent_long(');q=s.index('namespace wire045 {',p)
more=s[p:q]
where=o.index('struct PriorRegroup {')
o=o[:where]+o[where:] # retain source order anchors for integrity assertions
i=o.index('struct EarlyObservation045')
o=o[:i]+more+'\n'+o[i:]
marker='static EarlyObservation045 initial_observe('
i=o.index(marker)
o=o[:i]+a+'\n'+b+'''
#ifndef AHC045_EARLY_ARM
#define AHC045_EARLY_ARM -1
#endif
static int early_change_arm(){
    if constexpr(AHC045_EARLY_ARM>=0)return AHC045_EARLY_ARM;
    if(const char* s=std::getenv("AHC045_EARLY_ARM"))return s[0]-'0';
    return 0;
}
''' +o[i:]
old='''        latent(m,&out.panel,fit_end);
    }
    assert(out.used==m.used-q0);'''
new='''        const int arm=early_change_arm();
        const auto before_fit=Clock::now();
        bool applied=false;
        int done=0;
        if(arm==1){
            latent_long(m,&out.panel,fit_end);
            applied=out.panel.size()==8;
        }else{
            latent(m,&out.panel,fit_end);
            if(arm>=2&&out.panel.size()==8&&Clock::now()+std::chrono::milliseconds(2)<fit_end){
                std::vector<ahc045_axis::BoundingBox> boxes;
                boxes.reserve(m.n);
                for(auto p:m.pos)boxes.push_back({{p.lx,p.ly},{p.rx,p.ry}});
                auto copy=out.panel;
                ahc045_axis::AxisModel mod(boxes,m.inequalities);
                const auto cap=fit_end-std::chrono::milliseconds(1);
                for(int j=0;j<int(copy.size());++j){
                    if(Clock::now()>=cap)break;
                    const auto s=mod.repair(copy[j],1600,4,901232917u+j*1612617u,(arm==3||arm==4),cap);
                    if(s.performed!=1600)break;
                    ++done;
                }
                if(done==int(copy.size())&&arm!=4){out.panel.swap(copy);applied=true;}
            }
        }
#ifdef EARLY_CONDITION_AUDIT
        std::cerr<<"EC045 "<<arm<<' '<<out.used<<' '<<out.panel.size()<<' '<<applied<<' '<<done<<' '
              <<std::chrono::duration_cast<std::chrono::microseconds>(Clock::now()-before_fit).count()<<'\\n';
#else
        (void)before_fit;(void)applied;
#endif
    }
    assert(out.used==m.used-q0);'''
assert o.count(old)==1
o=o.replace(old,new)
(r/'src/early-condition-live.cpp').write_text(o)
