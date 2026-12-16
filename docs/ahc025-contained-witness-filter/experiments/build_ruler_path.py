#!/usr/bin/env python3
"""Shadow a true transitive fixed-ruler versioned proof against the existing top offer list."""
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'engine-bridge.cpp').read_text()
i=s.index('} // namespace forest025\n\nnamespace forest025 {\nstruct GroupOrder')
needle='} // namespace forest025'
s=s[:i]+s[i:].replace(needle,needle+'\n'+(p/'ruler_path.inc').read_text(),1)
def put(a,b):
 global s
 assert s.count(a)==1,(a,s.count(a))
 s=s.replace(a,b)
lo=s.index('template<bool SaveComparisons=false>\nvoid valueExchange')
hi=s.index('} // namespace forest025',lo)
t=s[lo:hi]
def put_local(a,b):
 global t
 assert t.count(a)==1,(a,t.count(a))
 t=t.replace(a,b)
put_local('''    auto ask=[&](Set x,Set y){return scale.cmp(x.items(),y.items());};''','''    auto ask=[&](Set x,Set y){
        const int z=scale.cmp(x.items(),y.items());
        if constexpr(WB_RPATH)if(SaveComparisons&&b.d>=3)
            rulerpath25::observed.observe(x,y,z,group,b.version);
        return z;
    };''')
put_local('''        if(!shortl.empty()&&best.cost>0){
            best={};''','''        if(!shortl.empty()&&best.cost>0){
            if constexpr(WB_RPATH)if(SaveComparisons&&b.d>=3)
                rulerpath25::observed.build(b.version,group,orient,book,b.n);
            best={};''')
put_local('''                const double v=gain/p.cost;
                p.value=.75*v+.25*p.value;''','''                const double v=gain/p.cost;
                p.value=.75*v+.25*p.value;
                if constexpr(WB_RPATH)if(SaveComparisons&&b.d>=3&&p.knownY==cert::unknown&&abs(p.knownX)==1){
                    const bool f=p.knownX==1;
                    ++rulerpath25::observed.contrasts;
                    const auto [r,k]=rulerpath25::observed.proof(f?p.a:p.b,f?p.b:p.a,f?p.x:p.y,f?p.y:p.x,book,true);
                    if constexpr(WB_RPATH>=2)if(r>=0){p.knownY=p.knownX;p.cost=0;p.value+=1.e6;}
                }''')
put_local('''        const int used0=scale.queries;
        // G=T+C.''','''        const int used0=scale.queries;
        int proof=0;
        if constexpr(WB_RPATH)if(SaveComparisons&&b.d>=3&&t==cert::unknown&&abs(s)==1){
            const bool f=s==1;
            const auto [r,k]=rulerpath25::observed.proof(f?a:c,f?c:a,f?x:y,f?y:x,book,false);
            if(r>=0){proof=s;++rulerpath25::observed.primary;}
        }
        auto askResidual=[&]{
            int sign=ask(A,B);
            if(proof){assert(sign==proof);++rulerpath25::observed.confirmed;}
            return sign;
        };
        // G=T+C.''')
s=s[:lo]+t+s[hi:]
# Only the block of the low/middle exchange loop uses the observed anchor.
lo=s.index('template<bool SaveComparisons=false>\nvoid valueExchange')
hi=s.index('} // namespace forest025',lo)
t=s[lo:hi].replace('t=ask(A,B);','t=askResidual();')
a='''    for(int g=0;g<b.d;++g)b.load[g]=sumMean(Set::from(b.group[g]),model);'''
assert t.count(a)==1
t=t.replace(a,'''    if constexpr(WB_RPATH_LOG)if(SaveComparisons&&b.d>=3){
        const auto& z=rulerpath25::observed;
        cerr<<"WB_RPATH "<<z.asked<<' '<<z.captured<<' '<<z.cached<<' '<<z.checked<<' '
            <<z.contrasts<<' '<<z.directProof<<' '<<z.newPath<<' '<<z.atLeastTwo<<' '
            <<z.primary<<' '<<z.confirmed<<'\\n';
    }
'''+a)
s=s[:lo]+t+s[hi:]
put('''        bounds.learn(bestLine,actual);++stat.used;
        if constexpr(WB_BRIDGE)''','''        bounds.learn(bestLine,actual);++stat.used;
        if constexpr(WB_RPATH)if(mode<=4)
            rulerpath25::observed.observe(bestLine.x,bestLine.y,actual,G,b.version);
        if constexpr(WB_BRIDGE)''')
(p/'engine-ruler-path.cpp').write_text(s)
