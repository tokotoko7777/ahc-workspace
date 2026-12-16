#!/usr/bin/env python3
"""Matched wall-time comparator: buy independent monotone initializations, not repair."""
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'engine-share.cpp').read_text()
a='namespace monotone17 {'
assert s.count(a)==1
s=s.replace(a,'''#ifndef AHC017_WARM_RESTARTS
#define AHC017_WARM_RESTARTS 0
#endif
namespace restart17 {
struct Stats{int tried=0,built=0,accepted=0,root_compares=0;I64 gain=0;} stat;
}
'''+a)
a='std::vector<int> build(const Roads& r,const Graph& g,const Sites& samples,TP until){'
assert s.count(a)==1
s=s.replace(a,a[:-2]+',int attempt=0){')
a='    std::sort(order.begin(),order.end(),[&](int a,int b){return std::pair(priority[a],a)>std::pair(priority[b],b);});'
assert s.count(a)==1
s=s.replace(a,a+'''
    if constexpr(AHC017_WARM_RESTARTS)if(attempt){
        SearchRng random{0x9e28dc441670aa2dull+uint64_t(attempt)*0x88f10837653fda51ull};
        const int width=attempt%2?8:14;
        // Within small neighboring priority bands use a physically different
        // exact monotone insertion ordering. Keep the global heavy-first
        // separation and the construction pricing intact for the control.
        for(int i=0;i<int(order.size());i+=width){
            const int stop=std::min(int(order.size()),i+width);
            for(int j=i;j<stop;++j)std::swap(order[j],order[j+random.next()%(stop-j)]);
        }
    }''')
a='''            auto guess=monotone17::build(r,g,roots,until-std::chrono::milliseconds(80));
            start=monotone17::select(g,roots,start,guess,until);'''
assert s.count(a)==1
s=s.replace(a,'''            auto guess=monotone17::build(r,g,roots,until-std::chrono::milliseconds(80));
            start=monotone17::select(g,roots,start,guess,until);
            if constexpr(AHC017_WARM_RESTARTS)for(int rep=1;rep<=AHC017_WARM_RESTARTS;++rep){
                if(SearchClock::now()+std::chrono::milliseconds(130)>=until)break;
                ++restart17::stat.tried;
                auto alternate=monotone17::build(r,g,roots,until-std::chrono::milliseconds(60),rep);
                if(alternate.empty())continue;
                ++restart17::stat.built;
                const int was=monotone17::stat.selected;
                // select() records cumulative evidence for its sole baseline
                // caller; restore that baseline's counters after this trial.
                const auto pre=monotone17::stat;
                monotone17::stat.compare=0;monotone17::stat.old_value=0;monotone17::stat.new_value=0;
                start=monotone17::select(g,roots,start,alternate,until);
                const auto after=monotone17::stat;
                restart17::stat.root_compares+=after.compare;
                if(after.selected!=was){
                    ++restart17::stat.accepted;restart17::stat.gain+=after.old_value-after.new_value;
                }
                monotone17::stat=pre;
            }''')
a='    const auto& sh=share17::profile;'
assert s.count(a)==1
s=s.replace(a,'''    const auto& rr=restart17::stat;
    std::cerr<<"restart_trial="<<rr.tried<<" restart_built="<<rr.built<<" restart_win="<<rr.accepted
             <<" restart_roots="<<rr.root_compares<<" restart_gain="<<rr.gain<<' ';
'''+a)
(p/'engine-restarts.cpp').write_text(s)
