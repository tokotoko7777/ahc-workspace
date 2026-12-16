#!/usr/bin/env python3
"""Maintain already-computed bag projections across single rank-one posterior updates."""
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'engine-exact-dual.cpp').read_text()
def put(a,b):
 global s
 assert s.count(a)==1,(a,s.count(a))
 s=s.replace(a,b)
a='''struct Moments {
    struct Term'''
put(a,'''#ifndef WB_AGG
#define WB_AGG 0
#endif
#ifndef WB_AGG_LOG
#define WB_AGG_LOG 0
#endif
struct Moments {
    bool aggregateCapture=false;
    double lastBeta=0.;
    array<double,100> lastDirection{};
    struct Term'''.replace('    array<double,100>', '    std::array<double,100>'))
put('''        const double a=(s?s:1)*lambda/sd, b=shrink/t;
        for(int i=0;i<n;++i){''','''        const double a=(s?s:1)*lambda/sd, b=shrink/t;
        if constexpr(WB_AGG)if(aggregateCapture){
            lastBeta=b;std::copy_n(v.begin(),n,lastDirection.begin());
        }
        for(int i=0;i<n;++i){''')
lo=s.index('template<bool SaveComparisons=false>\nvoid valueExchange')
hi=s.index('} // namespace forest025',lo)
t=s[lo:hi]
def put(a,b):
 global t
 assert t.count(a)==1,(a,t.count(a))
 t=t.replace(a,b)
put('''    update();
    int oldUpdates=model.updates''','''    int delta=0,full=0,rounding=0,age=0;
    double largest=0.;
    if constexpr(WB_AGG)if(SaveComparisons&&b.d>=3)model.aggregateCapture=true;
    auto rankOne=[&]{
        ++delta;++age;
        for(int g=0;g<b.d;++g){
            double u=0.;group[g].each([&](int i){u+=model.lastDirection[i];});
            m[g]=sumMean(group[g],model);
            const auto du=model.lastBeta*u;
            for(int j=0;j<b.n;++j)adj[g][j]-=du*model.lastDirection[j];
            vv[g]=0.;group[g].each([&](int i){vv[g]+=adj[g][i];});
        }
        if constexpr(WB_AGG==1){
            auto shifted=adj;
            update();
            double err=0.;for(int i=0;i<b.d;++i)for(int j=0;j<b.n;++j)err=max(err,abs(adj[i][j]-shifted[i][j]));
            largest=max(largest,err);rounding+=err>0.;
            assert(err<1.e-10);
        }
    };
    update();++full;
    int oldUpdates=model.updates''')
put('''        if(oldUpdates!=model.updates||kept){
            update();kept=0;oldUpdates=model.updates;
        }''','''        if(oldUpdates!=model.updates||kept){
            if(WB_AGG&&SaveComparisons&&b.d>=3&&!kept&&model.updates==oldUpdates+1&&(WB_AGG!=3||age<6))rankOne();
            else {update();++full;age=0;}
            kept=0;oldUpdates=model.updates;
        }''')
put('''    if constexpr(WB_DUAL_LOG)''','''    if constexpr(WB_AGG_LOG)if(SaveComparisons&&b.d>=3)
        cerr<<"WB_AGG "<<delta<<' '<<full<<' '<<rounding<<' '<<largest<<'\\n';
    if constexpr(WB_AGG)model.aggregateCapture=false;
    if constexpr(WB_DUAL_LOG)''')
s=s[:lo]+t+s[hi:]
(p/'engine-aggregate-update.cpp').write_text(s)
