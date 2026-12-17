from pathlib import Path
s=Path('library/polar_difference.hpp').read_text()
q='while(v.size()>2&&exact_cost(v.size())>budget)v=stage(std::move(v),mode);'
assert s.count(q)==1
p='''while(v.size()>2&&exact_cost(v.size())>budget){
            if(mode<3){v=stage(std::move(v),mode);continue;}
            // Independent exponential masses remain exponential after abs difference.
            // Fold as few pairs as possible, not a full level of sorted blocks.
            P a=v[0],b=v[1];v.erase(v.begin(),v.begin()+2);
            if(sign(a,b)<0)std::swap(a,b);
            v.push_back(a.subtract_smaller(b));++st.stages;
        }'''
Path('library/polar_fold.hpp').write_text(s.replace(q,p))
for fn in ['tests/polar.cpp','study.cpp']:
 z=Path(fn);z.with_stem(z.stem+'_fold').write_text(z.read_text().replace('polar_difference','polar_fold').replace('mode=0;mode<3','mode=3;mode<4'))
