#!/usr/bin/env python3
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'engine-global.cpp').read_text()
def put(a,b):
 global s
 assert s.count(a)==1,(a,s.count(a))
 s=s.replace(a,b)
put('''#ifndef WB_BANK''','''#ifndef WB_GATED
#define WB_GATED 0
#endif
#ifndef WB_REPLAN
#define WB_REPLAN 1
#endif
#ifndef WB_BANK''')
put('''            const auto z=proposals[it];
            assert((z.x|z.y).size()==z.x.size()+z.y.size());''','''            const auto z=proposals[it];
            assert((z.x|z.y).size()==z.x.size()+z.y.size());
            if constexpr(WB_GATED){
                if(z.auxiliary){
                    const int dir=book.infer(Cal[z.a],Cal[z.c]);
                    if(dir==cert::unknown||dir!=z.direction)continue;
                }
            }''')
put('''            double value=shrink*relevance/v;
            if(z.auxiliary&&mode==1){''','''            double value=shrink*relevance/v;
            if constexpr(WB_GATED>=2){
                if(z.auxiliary){
                    double V=0.;
                    Cal[z.a].each([&](int i){V+=cp[z.a][i]-cp[z.c][i];});
                    Cal[z.c].each([&](int i){V+=cp[z.c][i]-cp[z.a][i];});
                    // With global anchors the full loads provide only a conservative
                    // relevance heuristic, never a comparison or a numeric bound.
                    const double corr=path*path/max(1.e-8,V*v);
                    if(corr<.82)continue;
                    value*=min(1.,corr);
                }
            }
            if(z.auxiliary&&mode==1){''')
put('''        forest025::posteriorStart(b,m,rng,stop,30000);
        for(int i=0;i<N;++i)b.w[i]=max(.0001,m.mean[i]);''','''        if constexpr(WB_REPLAN)forest025::posteriorStart(b,m,rng,stop,30000);
        for(int i=0;i<N;++i)b.w[i]=max(.0001,m.mean[i]);
        if constexpr(!WB_REPLAN){
            for(int g=0;g<D;++g)b.load[g]=forest025::sumMean(Set::from(b.group[g]),m);
        }''')
(p/'engine-gated.cpp').write_text(s)
