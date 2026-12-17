"""Static development source for signed subset certification on a differencing tail."""
from pathlib import Path
p=Path('library/polar_fold.hpp')
s=p.read_text()
s=s.replace('#include <bit>','#include <bit>\n#include <cmath>\n#include <array>\n#include <limits>')
s=s.replace('int stages=0,','int scanned=0,deduced=0,signs=0,perfect=0,orient=0,tails=0,steps=0,strict=0,oldSigns=0;\n    int stages=0,')
s=s.replace('struct Exhausted{};', '''struct Exhausted{};
    struct Raw{Set a,b;int sign;};
    std::vector<Raw> pool;''')
s=s.replace('auto z=ask(a,b);assert(-1<=z&&z<=1);return z;', '''auto z=ask(a,b);assert(-1<=z&&z<=1);
        pool.push_back({a,b,z});return z;''')
hook='    std::vector<V> path;'
s=s.replace(hook,hook+'\n'+Path('signed_tail.inc').read_text())
hook='if(!branch)return best;'
s=s.replace(hook,hook+'''
        if(branch>=3){
            try{
                if(!budget||cmp(best.pos,best.neg)==0)return best;
                std::reverse(path.begin(),path.end());
                for(const V& roots:path){
                    if(int(roots.size())<5)continue;
                    if(int(roots.size())>D2_LIMIT||!budget)break;
                    if(tail(roots,best,branch))return best;
                }
            }catch(const Exhausted&){}
            return best;
        }''')
s=s.replace('#pragma once','#pragma once\n#ifndef D2_LIMIT\n#define D2_LIMIT 10\n#endif')
Path('library/polar_tail.hpp').write_text(s)
s=Path('study_fold.cpp').read_text().replace('polar_fold','polar_tail')
s=s.replace('while(q--)','''cerr<<"TAIL "<<t.tails<<' '<<t.oldSigns<<' '<<t.deduced<<' '<<t.signs<<' '<<t.strict<<' '<<t.steps<<' '<<t.perfect<<' '<<t.scanned<<'\\n';
    while(q--)''')
Path('study_tail.cpp').write_text(s)
z=Path('tests/polar_fold.cpp').read_text().replace('polar_fold','polar_tail').replace('rep<18','rep<2').replace('for(int b=0;b<2;b++)','for(int b:{0,3,4,5})')
Path('tests/polar_tail.cpp').write_text(z)
