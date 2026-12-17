#!/usr/bin/env python3
from pathlib import Path
from hashlib import sha256
p=Path('run/render_only.cpp');assert sha256(p.read_bytes()).hexdigest()=='30240bbb08672330d56015de5482fa8b834fe82019cf8e0672ff27024d113756'
t=p.read_text()
def patch(f,s):
 global t
 assert t.count(f)==1
 t=t.replace(f,s)
add=''
for f in ['tetra48.hpp','strip_path.hpp','path_cross48.hpp','k4_dual.inc']:
 v=Path('stage',f).read_text().replace('#pragma once\n','')
 for g in ('strip48.hpp','strip_path.hpp'):
  v=v.replace(f'#include "{g}"\n','')
 add+=v+'\n'
k='static void print_fraction(std::ostream& out,const dose48::Plate& p){'
patch(k,add+k)
patch('const std::string mode=argc==1?"old":argv[1];\n    assert(mode=="old"||mode=="shadow"||mode=="render");',
'''const std::string choice=argc==1?"render":argv[1];
    const int dual=choice=="dual-shadow"?1:choice=="dual19"?2:choice=="dual-portfolio"?3:choice=="dual-probe19"?4:choice=="dual-probe38"?5:0;
    const std::string mode=dual?"render":choice;
    assert(mode=="old"||mode=="shadow"||mode=="render");''')
patch('    long long dose_score=LLONG_MAX,proposed=LLONG_MAX;',
'''    std::optional<k4dual48::Build> cross4;
    if(dual){
        cross4=k4dual48::construct(s,start,bool(work));
        if(dual>=4){
            const auto& q=dual==4?cross4->q19:cross4->q38;
            assert(q.score<LLONG_MAX);
            q.p.print(std::cout);std::cerr<<"K4DUALPROBE "<<q.score<<'\\n';return 0;
        }
    }
    long long dose_score=LLONG_MAX,proposed=LLONG_MAX;''')
patch('    if(dose_score<best.absolute){',
'''    if(cross4){
        const auto& b=*cross4;
        const auto& c=(dual==3&&b.q38.score<b.q19.score)?b.q38:b.q19;
        const auto base=std::min(dose_score,best.absolute);
        const bool select=dual>=2&&c.score<base;
        std::cerr<<"K4DUAL arm "<<dual<<" old "<<base<<" applicable "<<b.eligible
          <<" q19 "<<b.q19.score<<" q38 "<<b.q38.score<<" q19_done "<<b.q19.done<<" q38_done "<<b.q38.done
          <<" q19_us "<<b.q19.us<<" q38_us "<<b.q38.us<<" prep_us "<<b.prep_us<<" build_us "<<b.total_us
          <<" chosen "<<(select?c.p.q:0)<<" selected_walls "<<(select?c.walls:0)
          <<" selected_wraps "<<(select?c.wraps:0)<<" selected_pours "<<(select?c.p.pours:0)
          <<" total_wall_us "<<k4dual48::usec(start,Clock::now())<<'\\n';
        if(select){c.p.print(std::cout);return 0;}
    }
    if(dose_score<best.absolute){''')
Path('run/k4_dual.cpp').write_text(t)
