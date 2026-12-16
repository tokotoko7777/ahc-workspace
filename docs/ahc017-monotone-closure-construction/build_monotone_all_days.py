#!/usr/bin/env python3
"""Lower-bound all receiver days rather than relying on an estimated top-D shortlist."""
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'engine-monotone-mixed.cpp').read_text()
a='namespace monobatch17 {'
assert s.count(a)==1
s=s.replace(a,'''#ifndef AHC017_MONO_ALLDAYS
#define AHC017_MONO_ALLDAYS 0
#endif
namespace monobatch17 {''')
a='''int groups=0,placed=0,unmatched=0,exact=0,choices=0,related=0;'''
assert s.count(a)==1
s=s.replace(a,'''int groups=0,placed=0,unmatched=0,exact=0,choices=0,related=0,lower=0,limit_visits=0;''')
a='''    int limit=0;
    for(int pos=0;pos<r.m;){'''
assert s.count(a)==1
s=s.replace(a,'''    auto lower=[&](int e,int day,I64 incumbent) {
        const auto q=g.e[e];
        I64 value=0;
        for(int i=0;i<nr;++i){
            const auto& tr=table[day*nr+i];
            const int v=tr.parent[q.a]==e?q.a:tr.parent[q.b]==e?q.b:-1;
            if(v<0)continue;
            int enter=INF_D;
            for(int j=g.off[v];j<g.off[v+1];++j){
                auto a=g.adj[j];
                if(a.id!=e&&colors[a.id]!=day)enter=std::min(enter,tr.dist[a.to]+a.w);
            }
            assert(enter>=tr.dist[v]);
            value+=I64(weight[i])*(enter-tr.dist[v]);
            if(value>incumbent)break;
        }
        return value;
    };
    int limit=0;
    for(int pos=0;pos<r.m;){''')
a='''        for(int q=0;q<count;++q){
            if(q>=AHC017_MONO_VISITS&&bestday>=0)break;
            if(SearchClock::now()>=until)return {};
            const int d=day_order[q];colors[e]=d;++stat.choices;'''
assert s.count(a)==1
s=s.replace(a,'''        for(int q=0;q<count;++q){
            if(!AHC017_MONO_ALLDAYS&&q>=AHC017_MONO_VISITS&&bestday>=0)break;
            if(SearchClock::now()>=until)return {};
            if constexpr(AHC017_MONO_ALLDAYS)if(bestday>=0&&q>=AHC017_MONO_VISITS&&
                SearchClock::now()+std::chrono::milliseconds(140)>=until){
                ++monobatch17::stats.limit_visits;break;
            }
            const int d=day_order[q];
            if constexpr(AHC017_MONO_ALLDAYS)if(bestday>=0){
                const auto floor=lower(e,d,bestloss);
                if(floor>bestloss||(floor==bestloss&&loads[d]>=loads[bestday])){
                    ++monobatch17::stats.lower;continue;
                }
            }
            colors[e]=d;++stat.choices;''')
a='''<<" group_eval="<<mb.exact<<" group_adjacent="<<mb.related<<' ';'''
assert s.count(a)==1
s=s.replace(a,'''<<" group_eval="<<mb.exact<<" group_adjacent="<<mb.related
             <<" all_days_bound="<<mb.lower<<" all_days_deadline="<<mb.limit_visits<<' ';''')
(p/'engine-monotone-alldays.cpp').write_text(s)
