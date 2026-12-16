#!/usr/bin/env python3
"""Reuse the identical Gaussian quadrature integral under simultaneous sign reversal."""
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'incumbent.cpp').read_text()
def put(a,b):
 global s
 assert s.count(a)==1,(a,s.count(a))
 s=s.replace(a,b)
put('''struct JointGain {
''','''#ifndef WB_DUAL
#define WB_DUAL 0
#endif
#ifndef WB_DUAL_LOG
#define WB_DUAL_LOG 0
#endif
#ifndef WB_DUAL_MORE
#define WB_DUAL_MORE 0
#endif
struct JointGain {
    static inline uint64_t calls=0,paired=0;
''')
put('''    static double bivariate(double a,double b,double r){''','''    static double integral(double a,double b,double r){''')
put('''        return clamp(Phi(a)*Phi(b)+z*ang*.15915494309189533577,0.,min(Phi(a),Phi(b)));
    }
    static double quadrant(double a,double b,double r){''','''        return z*ang*.15915494309189533577;
    }
    static double bivariate(double a,double b,double r){
        return clamp(Phi(a)*Phi(b)+integral(a,b,r),0.,min(Phi(a),Phi(b)));
    }
    static double quadrant(double a,double b,double r){''')
put('''    static double value(double mt,double mc,double st,double sc,double rc,int s,int t,int prior){''','''    static double withIntegral(double a,double b,double r,double in){
        const double c=sqrt(1-r*r);
        const double hb=(b-r*a)/c,ha=(a-r*b)/c;
        const double ap=phi(a), pa=Phi(a),pb=Phi(b);
        const double biv=clamp(pa*pb+in,0.,min(pa,pb));
        return max(0.,(a*b+r)*biv+b*ap*Phi(hb)+a*phi(b)*Phi(ha)+c*ap*phi(hb));
    }
    static double dualValue(double mt,double mc,double st,double sc,double rc,int s,int t,int prior){
        if constexpr(WB_DUAL_LOG)++calls;
        if(s!=cert::unknown||t!=cert::unknown||prior!=cert::unknown)
            return value(mt,mc,st,sc,rc,s,t,prior);
        if constexpr(WB_DUAL_LOG)++paired;
        const double r=clamp(rc,-.998,.998);
        const double a=mt/st,b=mc/sc;
        const double in=integral(a,b,r);
        // All quadrature inputs are even under (a,b) -> (-a,-b).
        // Calculate each normal CDF directly, not via 1-Phi, to preserve
        // exactly the evaluation path and the previous tie-breaking.
        double v=0.;
        v+=withIntegral(a,b,r,in);v+=withIntegral(-a,-b,r,in);
        return v*st*sc;
    }
    static double value(double mt,double mc,double st,double sc,double rc,int s,int t,int prior){''')
put('''                    constexpr int bound=44;
                    if(int(shortl.size())<bound''','''                    const int bound=(SaveComparisons&&b.d>=3&&WB_DUAL_MORE)?WB_DUAL_MORE:44;
                    if(int(shortl.size())<bound''')
put('''                auto calc=[&]{return JointGain::value(p.mt,p.mc,p.st,p.sc,p.corr,p.knownX,p.knownY,p.prior);};''','''                auto calc=[&]{
                    if constexpr(WB_DUAL&&SaveComparisons)if(b.d>=3)
                        return JointGain::dualValue(p.mt,p.mc,p.st,p.sc,p.corr,p.knownX,p.knownY,p.prior);
                    return JointGain::value(p.mt,p.mc,p.st,p.sc,p.corr,p.knownX,p.knownY,p.prior);
                };''')
put('''    for(int g=0;g<b.d;++g)b.load[g]=sumMean(Set::from(b.group[g]),model);
}
} // namespace forest025''','''    if constexpr(WB_DUAL_LOG)if(SaveComparisons&&b.d>=3)cerr<<"WB_DUAL "<<JointGain::paired<<' '<<JointGain::calls<<'\\n';
    for(int g=0;g<b.d;++g)b.load[g]=sumMean(Set::from(b.group[g]),model);
}
} // namespace forest025''')
(p/'engine-exact-dual.cpp').write_text(s)
