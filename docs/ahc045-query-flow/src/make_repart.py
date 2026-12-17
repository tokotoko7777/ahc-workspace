from pathlib import Path
import sys
r=Path(__file__).resolve().parent
base,name,mode=sys.argv[1:]
s=(r/(base+'.cpp')).read_text()
def f(a,b):
    global s
    assert s.count(a)==1,a
    s=s.replace(a,b)
f('#pragma GCC optimize("O3")\n','#pragma GCC optimize("O3")\n#define QF_REPART '+mode+'\n')
f('#ifndef AHC045_UNIT\nint main()', (r/'repart.inc').read_text()+'\n#ifndef AHC045_UNIT\nint main()')
f('const std::vector<unsigned char>& exclude){\n    using Clock', 'std::vector<unsigned char>& exclude){\n    using Clock')
f('''            known[z.a]=std::move(z.tree_a);known[z.b]=std::move(z.tree_b);
        }''','''            known[z.a]=std::move(z.tree_a);known[z.b]=std::move(z.tree_b);
            if(exclude.size()==size_t(m.m))exclude[z.a]=exclude[z.b]=1;
        }''')
f('''    if constexpr(D2_REUSE==1||D2_REUSE==2){
        std::vector<unsigned char> done(model.m);''','''    std::vector<unsigned char> done(model.m);
    if constexpr(D2_REUSE==1||D2_REUSE==2){''')
f('    if constexpr(QF_TAIL)qflow045::treelets(model,group,known,f,final_particles);','''    if constexpr(QF_REPART)f.core_q=qf_repart045::apply(model,group,known,final_particles,done,f);
    if constexpr(QF_TAIL)qflow045::treelets(model,group,known,f,final_particles);''')
f('    if constexpr(QF_TAIL||QF_HOLD||QF_CORE){','    if constexpr(QF_TAIL||QF_HOLD||QF_CORE||QF_REPART==2){')
f('        if(model.limit>=min_l && big>0){', '        if(model.limit>=min_l && (big>0||QF_REPART==2)){')
f('            f.reserve=std::min({lend,36,std::max(0,big/(model.limit-1)),std::max(0,strict_q-model.used-exact)});',
  '            f.reserve=std::min({lend,36,QF_REPART==2?16:std::max(0,big/(model.limit-1)),std::max(0,strict_q-model.used-exact)});')
f('(QF_TAIL||QF_CORE) && model.used<strict_q && big?&final_particles:nullptr',
  '(QF_TAIL||QF_CORE||QF_REPART) && model.used<strict_q?&final_particles:nullptr')
q=r/(name+'.cpp')
if q.exists():assert q.read_text()==s
else:q.write_text(s)
