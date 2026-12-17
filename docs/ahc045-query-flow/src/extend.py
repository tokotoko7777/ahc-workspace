"""Exact transformation from first experiment block to accepted v2 candidate code."""
from pathlib import Path
import argparse
p=argparse.ArgumentParser();p.add_argument('base');p.add_argument('name');p.add_argument('patch',nargs='+');a=p.parse_args()
r=Path(__file__).resolve().parent
s=(r/(a.base+'.cpp')).read_text()
def replace(x,y):
    global s
    assert s.count(x)==1,x
    s=s.replace(x,y)
opts=dict(v.split('=') for v in a.patch)
def setting(k,v):
    global s
    # Explicit set before #ifndef defaults (including settings added later).
    v=f"#define {k} {v}"
    a=s.find(f'#define {k} ')
    b=s.index('\n',a) if a>=0 else -1
    if a<0:replace('#pragma GCC optimize("O3")\n','#pragma GCC optimize("O3")\n'+v+'\n')
    else:s=s[:a]+v+s[b:]
for k,v in opts.items():setting(k,v)
if 'QF_V2' in opts:
    original=(r/'qflow.inc').read_text()
    replace(original,(r/'qflow_v2.inc').read_text())
    if 'QF_CORE' in opts:replace('#ifndef AHC045_UNIT\nint main()', (r/'core.inc').read_text()+'\n#ifndef AHC045_UNIT\nint main()')
    if 'QF_CORE' in opts:
        replace('    if constexpr(D2_REUSE==1||D2_REUSE==2){\n        std::vector<unsigned char> done(model.m);','''    std::vector<unsigned char> qf_excluded(model.m);
    if constexpr(D2_REUSE==1||D2_REUSE==2){
        auto& done=qf_excluded;''')
        replace('    f.tree=model.used;', '''    if constexpr(QF_CORE)qf_core045::apply(model,group,known,f,qf_excluded);
    f.tree=model.used;''')
if 'QF_TAIL_MATCH' in opts:
    assert opts['QF_TAIL_MATCH']=='1'
    replace('for(int i=0;i<int(w.slot.size());++i)T[w.slot[i]]=ret[i];','for(int i=0;i<int(w.slot.size());++i)T[w.slot[i]]=ret[i];')
out=r/(a.name+'.cpp')
if out.is_file():assert out.read_text()==s,a.name
else:out.write_text(s)
