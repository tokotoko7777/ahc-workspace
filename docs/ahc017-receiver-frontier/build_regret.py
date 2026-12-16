#!/usr/bin/env python3
"""Separate construction parent: recalculate urgency only when available worker day changes."""
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'engine-frontier-restart.cpp').read_text()
def put(a,b):
 global s
 assert s.count(a)==1,(s.count(a),a)
 s=s.replace(a,b)
put('namespace monotone17 {\nstruct Stats', '''#ifndef AHC017_WARM_REGRET
#define AHC017_WARM_REGRET 0
#endif
namespace regret17 {
struct Stats{int reordered=0,miss=0,hit=0,pressure=0,comparison=0;} st;
}
namespace monotone17 {
struct Stats''')
start=s.index('    auto choose=[&](int e)')
end=s.index('    auto group=[&]',start)
t=s[start:end]
old='''    auto choose=[&](int e) {'''
assert t.count(old)==1
t=t.replace(old,'''    std::vector<std::array<I64,32>> stored(AHC017_WARM_REGRET?r.m:0);
    std::vector<std::array<unsigned,32>> versions(AHC017_WARM_REGRET?r.m:0);
    std::array<unsigned,32> change{};change.fill(1);
    auto quote=[&](int e,int d) {
        if constexpr(!AHC017_WARM_REGRET)return damage(e,d,false);
        else {
            if(versions[e][d]==change[d]){++regret17::st.hit;return stored[e][d];}
            ++regret17::st.miss;versions[e][d]=change[d];
            return stored[e][d]=damage(e,d,false);
        }
    };
    auto choose=[&](int e) {''')
t=t.replace('risk[d]=damage(e,d,false);','risk[d]=quote(e,d);')
s=s[:start]+t+s[end:]
a='''            colors[e]=p.day;++loads[p.day];++stat.placed;'''
put(a,a+'''if constexpr(AHC017_WARM_REGRET)++change[p.day];''')
put('''        const int e=order[pos++];
        const int count=choose(e);''','''        if constexpr(AHC017_WARM_REGRET)if(!AHC017_MONO_BATCH){
            // Lazily order only the next high-priority pending edges. Commit
            // the one whose cheap options disappear soonest, not the one
            // that merely looked expensive in the empty initial graph.
            int chosen=pos;
            std::tuple<I64,I64,I64,I64> merit{-1,-1,-1,-1};
            for(int j=pos;j<std::min(r.m,pos+5);++j){
                const int e=order[j];int have=0,equal=0;I64 min0=I64(1ll)<<56,min1=min0;
                for(int d=0;d<r.d;++d)if(loads[d]<soft){
                    ++have;
                    const I64 q=quote(e,d);
                    if(q<min0){min1=min0;min0=q;equal=1;}
                    else if(q==min0){++equal;min1=min0;}
                    else min1=std::min(min1,q);
                }
                if(!have)continue;
                const I64 regret=min1-min0;
                std::tuple<I64,I64,I64,I64> value;
                if constexpr(AHC017_WARM_REGRET==1){
                    value={regret,-equal,min0,priority[e]};
                }else{
                    // Distinct urgency: a relative score prices deterioration
                    // after banning the best day; if several are virtually
                    // equivalent, give original high-priority order a chance.
                    const I64 fraction=(regret>1'000'000'000'000ll)?regret:
                       (regret*4096/std::max<I64>(1,min0));
                    value={-equal,fraction,min0,priority[e]};
                }
                if(j==pos||value>merit){chosen=j;merit=value;}
                ++regret17::st.comparison;
            }
            if(chosen!=pos){std::swap(order[pos],order[chosen]);++regret17::st.reordered;}
            regret17::st.pressure+=std::get<0>(merit)>0;
        }
        const int e=order[pos++];
        const int count=choose(e);''')
put('''        colors[e]=bestday;++loads[bestday];++stat.placed;''','''        colors[e]=bestday;++loads[bestday];++stat.placed;
        if constexpr(AHC017_WARM_REGRET)++change[bestday];''')
put('''    const auto& wr=restart17::stat;''','''    const auto& rg=regret17::st;
    std::cerr<<"warm_regret_reordered="<<rg.reordered<<" warm_regret_cache_hit="<<rg.hit<<" warm_regret_cache_miss="<<rg.miss
             <<" warm_regret_pressure="<<rg.pressure<<" warm_regret_compared="<<rg.comparison<<' ';
    const auto& wr=restart17::stat;''')
(p/'engine-frontier-regret.cpp').write_text(s)
