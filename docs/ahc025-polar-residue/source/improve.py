from pathlib import Path
s=Path('library/polar_tail.hpp').read_text()
s=s.replace('#ifndef D2_LIMIT','#ifndef FJ_PLAN\n#define FJ_PLAN 0\n#endif\n#ifndef D2_BANK\n#define D2_BANK 0\n#endif\n#ifndef D2_LIMIT')
hook='    V stage('
s=s.replace(hook,Path('ford.inc').read_text()+hook)
s=s.replace('exact_cost(v.size())>budget','mandatory(v.size())+(D2_BANK&&v.size()>=12?D2_BANK:0)>budget')
s=s.replace('P best=finish(sort(v),0,0,true);','P best=finish(FJ_PLAN?ford(v):sort(v),0,0,true);')
s=s.replace('if(branch>=3){','if(branch>=3){')
s=s.replace('if(tail(roots,best,branch))return best;','if(tail(roots,best,branch>=6?branch-2:branch))return best;')
s=s.replace('catch(const Exhausted&){}\n            return best;', '''catch(const Exhausted&){}
            if(branch<6||!budget)return best;
            std::reverse(path.begin(),path.end());''')
s=s.replace('if(branch==2&&variant==0&&x.size()<=5)continue;', '''if(branch==2&&variant==0&&x.size()<=5)continue;
                    if(branch>=6&&x.size()<=D2_LIMIT)continue;''')
# Diagnostics count branch leaves as well as exact searches after extension.
Path('library/polar_joint.hpp').write_text(s)
for name in ['study_tail.cpp','tests/optimal.cpp','tests/polar_tail.cpp']:
 z=Path(name)
 out=z.with_stem(z.stem.replace('tail','joint').replace('optimal','optjoint'))
 t=z.read_text().replace('polar_tail','polar_joint')
 t=t.replace('for(int branch:{3,4,5})','for(int branch:{6,7})')
 t=t.replace('for(int b:{0,3,4,5})','for(int b:{0,6})').replace('rep<2','rep<5')
 out.write_text(t)
