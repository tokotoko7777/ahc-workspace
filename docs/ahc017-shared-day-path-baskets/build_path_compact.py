#!/usr/bin/env python3
"""Only keep repair edges from the path witness unless capacity demands an ejection."""
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'engine-share-witness.cpp').read_text()
a='namespace share17 {\nstruct PathGuide'
assert s.count(a)==1
s=s.replace(a,'''#ifndef AHC017_PATH_COMPACT
#define AHC017_PATH_COMPACT 0
#endif
#ifndef AHC017_PATH_REQUIRED
#define AHC017_PATH_REQUIRED 0
#endif
'''+a)
a='''        for(int j=1;j<w.q&&w.n<4;++j){
            const int d=w.date[j];
            int e=-1;I64 aux=std::numeric_limits<I64>::min();'''
b='''        int vac=0;
        for(int j=1;j<w.q;++j)vac+=r.k-load[w.date[j]];
        for(int j=1;j<w.q&&w.n<4;++j){
            const int d=w.date[j];
            if constexpr(AHC017_PATH_COMPACT)
                if(vac>=selected||load[d]<r.k)continue;
            int e=-1;I64 aux=std::numeric_limits<I64>::min();'''
assert s.count(a)==1
s=s.replace(a,b)
a='''            if(e>=0)w.edge[w.n++]=e;
        }
        if(w.n<3){w.q=0;return w;}'''
b='''            if(e>=0){w.edge[w.n++]=e;++vac;}
        }
        if(w.n<(AHC017_PATH_COMPACT?2:3)){w.q=0;return w;}'''
assert s.count(a)==1
s=s.replace(a,b)
a='''        if(!path)w=choose(r,g,sites,tree,x,load,index,guide,p,rng,AHC017_SHARE_PICK);
        if(!w.q){++profile.no_menu;return false;}'''
b='''        if(!path){
            if constexpr(AHC017_PATH_REQUIRED){++profile.no_menu;return false;}
            w=choose(r,g,sites,tree,x,load,index,guide,p,rng,AHC017_SHARE_PICK);
        }
        if(!w.q){++profile.no_menu;return false;}'''
assert s.count(a)==1
s=s.replace(a,b)
(p/'engine-path-compact.cpp').write_text(s)
