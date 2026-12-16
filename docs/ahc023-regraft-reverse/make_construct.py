#!/usr/bin/env python3
from pathlib import Path
import argparse
p=argparse.ArgumentParser()
p.add_argument('base',type=Path);p.add_argument('out',type=Path)
p.add_argument('--budget',type=int,default=110)
p.add_argument('--style',type=int,default=0)
p.add_argument('--construct-only',action='store_true')
a=p.parse_args();s=a.base.read_text()
part=(Path(__file__).resolve().parent/'reverse_construct.part').read_text()
x='#define RC_BUILD_MS '+str(a.budget)+'\n#define RC_STYLE '+str(a.style)+'\n#define RC_ONLY '+str(int(a.construct_only))+'\n'
begin=s.index('#ifndef AHC023_GATE_TEST_ONLY\nint main() {')
s=s[:begin]+part+'\n'+s[begin:]
middle='    gate_lns::Diagnostic diag;\n    if constexpr(AHC023_GATE_POLICY!=0)'
assert s.count(middle)==1
s=s.replace(middle,'''    int baselineArea=0;
    for(auto z:result)baselineArea+=crops[z.crop].end-crops[z.crop].start+1;
    const auto constructionStop=RC_ONLY?gate_lns::Clock::time_point::max():
        std::min(stop,gate_lns::Clock::now()+std::chrono::milliseconds(RC_BUILD_MS));
    bool usedReverse=false;int reverseArea=0,reverseN=0,reverseVisit=0;
    for(int i=0;i<(RC_ONLY?1:11)&&gate_lns::Clock::now()<constructionStop;++i){
        auto z=reverse_construct::build(adj,root,t,crops,(RC_STYLE+i)%6,
            constructionStop,4015743ULL+i*13932393ULL);
        if(z.area>0){
            assert(gate_lns::exact_valid(root,t,crops,adj,z.plan));
            ++reverseN;reverseVisit+=z.visits;reverseArea=std::max(reverseArea,z.area);
        }
        if(z.area>0&&(RC_ONLY||z.area>baselineArea)){
            baselineArea=z.area;result=std::move(z.plan);usedReverse=true;
        }
    }
    std::cerr<<" rc_built="<<reverseN<<" rc_area="<<reverseArea<<" rc_best="<<baselineArea
        <<" rc_used="<<usedReverse<<" rc_visit="<<reverseVisit<<' ';
    gate_lns::Diagnostic diag;
    if constexpr(AHC023_GATE_POLICY!=0&&!RC_ONLY)''')
a.out.write_text(x+s)
