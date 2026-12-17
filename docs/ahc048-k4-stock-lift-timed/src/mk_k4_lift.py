#!/usr/bin/env python3
# Make a standalone GNU C++23 candidate without editing the protected source.
import hashlib
from pathlib import Path
f=Path('run/render_only.cpp')
assert hashlib.sha256(f.read_bytes()).hexdigest()=='30240bbb08672330d56015de5482fa8b834fe82019cf8e0672ff27024d113756'
src=f.read_text()
def once(a,b):
 global src
 assert src.count(a)==1
 src=src.replace(a,b)
others=[]
for fname in ('tetra48.hpp','strip_path.hpp','k4_lift.inc'):
 text=Path('stage',fname).read_text().replace('#pragma once\n','').replace('#include "strip48.hpp"\n','')
 others.append(text)
once('static void print_fraction(std::ostream& out,const dose48::Plate& p){',
    '\n'+'\n'.join(others)+'\nstatic void print_fraction(std::ostream& out,const dose48::Plate& p){')
once('const std::string mode=argc==1?"old":argv[1];\n    assert(mode=="old"||mode=="shadow"||mode=="render");',
    '''const std::string arm4=argc==1?"render":argv[1];
    const int k4=arm4=="k4-shadow"?1:arm4=="k4-coarse"?2:arm4=="k4-adj"?3:arm4=="k4-probe-coarse"?4:arm4=="k4-probe-adj"?5:0;
    const std::string mode=k4?"render":arm4;
    assert(mode=="old"||mode=="shadow"||mode=="render");''')
once('    long long dose_score=LLONG_MAX,proposed=LLONG_MAX;',
    '''    std::optional<light4_48::Lift> lift4;
    if(k4&&s.k==4){
        lift4=light4_48::build(s,start+std::chrono::milliseconds(35),bool(work));
        if(k4>=4){
            const auto& give=k4==4?lift4->coarse:lift4->adj;
            assert(give.score<LLONG_MAX);
            give.plate.print(std::cout);
            std::cerr<<"K4PROBE "<<give.score<<' '<<give.plate.pours<<' '<<give.plate.ops.size()<<'\\n';
            return 0;
        }
    }
    long long dose_score=LLONG_MAX,proposed=LLONG_MAX;''')
once('    if(dose_score<best.absolute){',
    '''    if(lift4){
        const auto& v=*lift4;
        const auto& c=k4==3?v.adj:v.coarse;
        const auto integer=std::min(dose_score,best.absolute);
        const bool choose=(k4==2||k4==3)&&c.score<integer;
        std::cerr<<"K4LIFT arm "<<k4<<" integer "<<integer<<" coarse "<<v.coarse.score<<" adj "<<v.adj.score
            <<" covered "<<v.requests<<" mixed "<<v.mixed<<" tried "<<v.tries<<" accepted "<<v.accepted
            <<" prep_us "<<v.prep_us<<" greedy_us "<<v.greedy_us<<" adj_us "<<v.adj_us<<" emit_us "<<v.emit_us
            <<" total_us "<<v.total_us<<" chosen "<<choose<<" lift_ops "<<c.plate.ops.size()
            <<" lift_pours "<<c.plate.pours<<" total_wall_us "<<light4_48::usec(start,Clock::now())<<'\\n';
        if(choose){c.plate.print(std::cout);return 0;}
    }
    if(dose_score<best.absolute){''')
Path('run/k4_lift.cpp').write_text(src)
