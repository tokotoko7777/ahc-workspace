from pathlib import Path
p=Path('baseline.cpp')
s=p.read_text()
def change(a,b):
    global s
    assert s.count(a)==1,a
    s=s.replace(a,b)
change('#include "kernel.hpp"','#include "kernel.hpp"\n#include "grouped-gradient.hpp"')
a='''        Scratch base(n,cnt),lazy(n,cnt),sparse(n,cnt),hybrid(n,cnt);'''
change(a,a+'''
        Rows rows(q,cnt);Grouped fused(n,cnt);''')
a='''            hybrid.calc(x,e,q,Mode::Hybrid);'''
change(a,a+'''
            fused.calc(x,e,rows);check_vec(base.force(),fused.force());
            for(int i=0;i<cnt;++i)assert(same(base.delta()[i],fused.delta()[i]));''')
change('Result run(const Geometry& g,Mode mode,int R,int S,uint64_t seed){',
       'Result run(const Geometry& g,int mode,int R,int S,uint64_t seed){')
change('Scratch s(n,m);RNG r{seed};Result output;output.x.reserve(R*n);',
       '''Scratch s(n,m);Grouped other(n,m);const auto setup=clock_cpu();Rows layout(g.cmp,m);
    const auto overhead=clock_cpu()-setup;
    RNG r{seed};Result output;output.x.reserve(R*n);''')
change('const auto w=s.calc(x,g.edges,g.cmp,mode);',
       'const auto w=mode==4?other.calc(x,g.edges,layout):s.calc(x,g.edges,g.cmp,static_cast<Mode>(mode));')
change('const auto& force=s.force();','const auto& force=mode==4?other.force():s.force();')
change('output.time=clock_cpu()-t;','output.time=clock_cpu()-t+(mode==4?overhead:0);')
change('int main(){','''int main(int argc,char** argv){
    assert(argc==1||argc==2);
    const bool original=argc==2&&std::string_view(argv[1])=="original";''')
change('uint64_t seed=0x048e7fe36bde3331ULL;',
       'uint64_t seed=original?0x048e7fe36bde3331ULL:0xc5694652a4de441dULL;')
change('#include <tuple>','#include <tuple>\n#include <string_view>')
change('''        array<Result,4> v;
        for(int i=0;i<4;++i){
            const int u=(i+a)%4;v[u]=run(g,static_cast<Mode>(u),R,S,seed^a);
        }
        for(int j=1;j<4;++j){''','''        array<Result,5> v;
        const int order[]{0,2,4,1,3};
        for(int i=0;i<5;++i){
            const int u=order[(i+a)%5];v[u]=run(g,u,R,S,seed^a);
        }
        for(int j=1;j<5;++j){''')
change('for(int j=0;j<4;++j){\n            const auto& r=v[j];',
       'for(int j=0;j<5;++j){\n            const auto& r=v[j];')
Path('study.cpp').write_text(s)
