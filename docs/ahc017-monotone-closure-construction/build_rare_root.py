#!/usr/bin/env python3
"""Inspect a cheap independent root only on moves masked by cancellation."""
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'engine-region-robust.cpp').read_text()
a='namespace floor17 {\nstruct Floor'
assert s.count(a)==1
s=s.replace(a,(p/'rare_root.inc').read_text()+'\n'+a)
lo=s.index('namespace floor17 {\nstruct Floor');hi=s.index('#ifndef AHC017_NO_MAIN',lo)
t=s[lo:hi]
def put(a,b):
 global t
 assert t.count(a)==1,(a,t.count(a))
 t=t.replace(a,b)
put('''    std::vector<unsigned> timestamp(r.d,1);''','''    std::vector<unsigned> timestamp(r.d,1);
    rare17::Probe probe;
    SearchRng rare{0x2484cb230508da41ULL};
    if constexpr(AHC017_RARE_ROOT)probe.begin(sites,xy,r.d);''')
put('''            if(veto){++risk17::log.veto;risk17::log.waived-=delta;}''','''            if constexpr(AHC017_RARE_ROOT){
                veto=false;
                if(masked&&flip>0){
                    const int area=std::max_element(by_reg,by_reg+4)-by_reg;
                    veto=probe.reject(sys,x,p,timestamp,sites,delta,area,rare,stop);
                }
            }
            if(veto){++risk17::log.veto;risk17::log.waived-=delta;}''')
s=s[:lo]+t+s[hi:]
a='''    const auto& rr=risk17::log;'''
assert s.count(a)==1
s=s.replace(a,'''    const auto& r0=rare17::log;
    std::cerr<<"rare_eligible="<<r0.eligible<<" rare_runs="<<r0.runs<<" rare_veto="<<r0.veto
             <<" rare_hit="<<r0.hit<<" rare_miss="<<r0.miss<<" rare_cancelled="<<r0.cancelled<<' ';
'''+a)
(p/'engine-rare-root.cpp').write_text(s)
