from pathlib import Path
s=Path('study.cpp').read_text()
def replace(before,after):
 global s
 assert s.count(before)==1,before
 s=s.replace(before,after)
replace('namespace hinge {',Path('library/positive-tilt.hpp').read_text().replace('#pragma once','')+Path('spacing.inc').read_text()+'\nnamespace hinge {')
replace('''                    else if(hinge::high)hinge::ep.observeHigh(*model,l,r,result,hinge::refresh);''','''                    else if(hinge::high){
                        hinge::ep.observeHigh(*model,l,r,result,hinge::refresh);
                        spacing25::updater.apply(*model);
                    }''')
replace('if(mode==1||mode>=4)', 'if(mode==1||(mode>=4&&mode<=6))')
replace('''          scale.model=model.get();
          const int endbank''','''          if(mode>=7&&hinge::exact)
              spacing25::updater.prepare(*model,ordered,double(n)/d,mode);
          scale.model=model.get();
          const int endbank''')
replace('''    {auto a=pivot25::audit;''','''    std::cerr<<"GAP "<<spacing25::updater.rows.size()<<" "<<spacing25::updater.calls<<" "<<spacing25::updater.moved<<"\\n";
    {auto a=pivot25::audit;''')
Path('gaps.cpp').write_text(s)
