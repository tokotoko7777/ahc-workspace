#!/usr/bin/env python3
"""Dynamically schedule constrained edge variables before soft ones."""
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'engine-monotone-alldays.cpp').read_text()
a='namespace monobatch17 {'
assert s.count(a)==1
s=s.replace(a,'''#ifndef AHC017_FAILFIRST
#define AHC017_FAILFIRST 0
#endif
namespace monobatch17 {''')
a='''lower=0,limit_visits=0;'''
assert s.count(a)==1
s=s.replace(a,'''lower=0,limit_visits=0,priority_eval=0,priority_changed=0,priority_hit=0;''')
a='''    int limit=0;
    for(int pos=0;pos<r.m;){
        if(SearchClock::now()>=until)return {};'''
assert s.count(a)==1
s=s.replace(a,'''    static_assert(!AHC017_FAILFIRST||!AHC017_MONO_BATCH,"alternate construction modes");
    struct Loss{unsigned epoch=0;I64 estimate=0;};
    std::vector<Loss> future(AHC017_FAILFIRST?r.m*r.d:0);
    std::vector<unsigned> epoch(AHC017_FAILFIRST?r.d:0,1);
    auto priority_now=[&](int e){
        I64 min=std::numeric_limits<I64>::max(),second=min;
        int zero=0;
        for(int d=0;d<r.d;++d)if(loads[d]<soft){
            auto& z=future[e*r.d+d];
            if(z.epoch!=epoch[d]){
                z={epoch[d],damage(e,d,false)};
                ++monobatch17::stats.priority_eval;
            }else ++monobatch17::stats.priority_hit;
            const I64 calc=z.estimate;
            if(calc==0)++zero;
            if(calc<min){second=min;min=calc;}
            else if(calc<second)second=calc;
        }
        // Zero in this ranking means the edge is outside every selected
        // shortest-path tree, which certifies zero loss and connectivity.
        // Positive values are only estimates, not exact branch pruning.
        I64 regret=second==std::numeric_limits<I64>::max()?0:second-min;
        if constexpr(AHC017_FAILFIRST>=2)return std::tuple(-regret,zero,-min);
        else return std::tuple(I64(zero),int(second==min),-min);
    };
    int limit=0;
    for(int pos=0;pos<r.m;){
        if(SearchClock::now()>=until)return {};
        if constexpr(AHC017_FAILFIRST)if(SearchClock::now()+std::chrono::milliseconds(90)<until){
            int best=pos;auto a=priority_now(order[pos]);
            for(int q=pos+1;q<std::min(pos+6,r.m);++q){
                const auto b=priority_now(order[q]);
                if(b<a)best=q,a=b;
            }
            if(best!=pos){
                ++monobatch17::stats.priority_changed;
                // Stable extraction: unplaced priority order remains pinned.
                std::rotate(order.begin()+pos,order.begin()+best,order.begin()+best+1);
            }
        }''')
a='''        colors[e]=bestday;++loads[bestday];++stat.placed;'''
assert s.count(a)==1
s=s.replace(a,a+'''
        if constexpr(AHC017_FAILFIRST)++epoch[bestday];''')
a='''<<" all_days_bound="<<mb.lower<<" all_days_deadline="<<mb.limit_visits<<' ';'''
assert s.count(a)==1
s=s.replace(a,'''<<" all_days_bound="<<mb.lower<<" all_days_deadline="<<mb.limit_visits
             <<" priority_eval="<<mb.priority_eval<<" priority_change="<<mb.priority_changed
             <<" priority_hit="<<mb.priority_hit<<' ';''')
(p/'engine-monotone-failfirst.cpp').write_text(s)
