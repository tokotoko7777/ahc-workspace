#!/usr/bin/env python3
"""Use unrestricted shortest-path blockage to propose linked edges, same accept cost."""
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'engine-share-cutoff.cpp').read_text()
a='struct Live {\n    std::vector<::Patch> saved;'
assert s.count(a)==1
# Join PathGuide to the active share17 namespace outside its helper declarations.
s=s.replace(a,'}\n'+(p/'path_witness.inc').read_text()+'\nnamespace share17 {\n'+a)
a='endpoint_infinite=0,row_prunes=0,row_roots_saved=0;'
assert s.count(a)==1
s=s.replace(a,'endpoint_infinite=0,row_prunes=0,row_roots_saved=0,path_witness=0,path_commit=0;')
a='    I64 gain=0;\n} profile;'
assert s.count(a)==1
s=s.replace(a,'    I64 gain=0,path_excess=0;\n} profile;')
a='''    explicit Live(int n):saved(AHC017_SHARE?AHC017_SHARE_D*n:0) {}'''
b='''    PathGuide paths;
    explicit Live(int n):saved(AHC017_SHARE?std::max(AHC017_SHARE_D,AHC017_SHARE_PATH?3:0)*n:0),paths(n) {}'''
assert s.count(a)==1
s=s.replace(a,b)
a='''        const Window w=choose(r,g,sites,tree,x,load,index,guide,p,rng,AHC017_SHARE_PICK);
        if(!w.q){++profile.no_menu;return false;}'''
b='''        Window w;
        bool path=false;
        if constexpr(AHC017_SHARE_PATH)if(paths.sync(sys,sites,stop)){
            w=paths.offer(r,g,sites,tree,x,load,index,guide,p,rng);path=w.q!=0;
        }
        if(!path)w=choose(r,g,sites,tree,x,load,index,guide,p,rng,AHC017_SHARE_PICK);
        if(!w.q){++profile.no_menu;return false;}'''
assert s.count(a)==1
s=s.replace(a,b)
a='++profile.commits;profile.used_multiple+=z.count>1;profile.retimed+=z.count;'
assert s.count(a)==1
s=s.replace(a,a+'\n        profile.path_commit+=path;')
a='''<<" share_root_saved="<<sh.row_roots_saved<<' ';'''
assert s.count(a)==1
s=s.replace(a,'''<<" share_root_saved="<<sh.row_roots_saved<<" share_path_found="<<sh.path_witness
             <<" share_path_commit="<<sh.path_commit<<" share_path_excess="<<sh.path_excess<<' ';''')
(p/'engine-share-witness.cpp').write_text(s)
