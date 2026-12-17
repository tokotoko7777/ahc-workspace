from pathlib import Path
import sys
r=Path(__file__).resolve().parent
old,name,method=sys.argv[1:]
s=(r/(old+'.cpp')).read_text()
def f(a,b):
    global s
    assert s.count(a)==1,a
    s=s.replace(a,b)
f('#pragma GCC optimize("O3")\n','#pragma GCC optimize("O3")\n#define QF_BOUNDS '+method+'\n')
f('struct Model {',
  '\n'.join(x for x in (r/'../library/ordinal_interval_dag.hpp').read_text().splitlines() if not x.startswith('#pragma once'))+'\nstruct Model {')
f('    std::vector<unsigned char> hit;','''    std::vector<unsigned char> hit,bounded;
    unsigned tightened=0;
    void propagate(){
        // m.lower/m.upper retain the true length under every actual reply.
        // Compute in both arms; the shadow discards the sharpened intervals.
        auto l=lower,r=upper;
        const bool ok=ahc_ordinal_intervals::tighten(l,r,inequalities);assert(ok);
        bounded.resize(n*n);
        int count=0;double cut=0;
        for(int i=0;i<n*n;++i)if(l[i]>lower[i]||r[i]<upper[i]){
            ++count;cut+=(upper[i]-lower[i])-(r[i]-l[i]);bounded[i]=1;
            if constexpr(QF_BOUNDS!=3)cost[i]=std::clamp(cost[i],l[i],r[i]);
        }
        if constexpr(QF_BOUNDS!=3){lower.swap(l);upper.swap(r);tightened+=count;}
        else std::fill(bounded.begin(),bounded.end(),0);
#ifdef QFLOW_AUDIT
        std::cerr<<"QFBOUND "<<used<<' '<<count<<' '<<int64_t(cut)<<'\\n';
#endif
    }''')
f('        latent(m,&out.panel,fit_end);','''        m.propagate();
        latent(m,&out.panel,fit_end);''')
f('    struct End{uint16_t a,b;float w;};','    struct End{uint16_t a,b;float lo,hi;};')
f('        ends.push_back({uint16_t(a),uint16_t(b),0.0f});','''        const bool live=!model.bounded.empty()&&model.bounded[code];
        ends.push_back({uint16_t(a),uint16_t(b),
            live?model.lower[code]*scale:0.f,live?(model.upper[code]+1)*scale:100000.f});''')
assert s.count('                auto [a,b,_]=er[e];')==2
s=s.replace('                auto [a,b,_]=er[e];','                const auto a=er[e].a,b=er[e].b;')
f('''            std::fill_n(delta,ne,0.0f);
            for(int j=0;j<nc;++j){''','''            for(int e=0;e<ne;++e){
                const auto& v=er[e];const float d=dist[e];
                delta[e]=.8f*(d<v.lo?d-v.lo:d>v.hi?d-v.hi:0.f);
            }
            for(int j=0;j<nc;++j){''')
f('    if constexpr(LATENT_ENABLE)latent(model,nullptr,','''    if constexpr(QF_BOUNDS==2)model.propagate();
    if constexpr(LATENT_ENABLE)latent(model,nullptr,''')
q=r/(name+'.cpp')
if q.is_file():assert q.read_text()==s
else:q.write_text(s)
