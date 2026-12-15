from pathlib import Path
P=Path(__file__).parent
from bit_frontier import transform
from trim_transform import trim_transform
s=trim_transform(transform((P/'frozen_frontier.cpp').read_text()))
p=''.join(line for line in (P/'coverage.hpp').read_text().splitlines(keepends=True) if not line.startswith(('#pragma once','#include ')))
f=(P/'feedback.part').read_text()+'\n'+(P/'splice.part').read_text()+'\n'+(P/'trim.part').read_text()
s=s.replace('} // namespace frontier','} // namespace frontier\n\n'+p+'\n'+f)
s=s.replace('    const auto due=Clock::now()+chrono::milliseconds(AHC036_BUDGET_MS);', '''    const auto end=Clock::now()+chrono::milliseconds(AHC036_BUDGET_MS);
#ifdef AHC036_SPLICE
    const auto due=end-chrono::milliseconds(AHC036_SPLICE);
#else
    const auto due=end;
#endif''')
s=s.replace('    if(AHC036_MODE==3||AHC036_MODE==4){','''    feedback::Data obs;
    if(AHC036_MODE==3||AHC036_MODE==4){
#ifdef AHC036_TRIM
        auto trims=trim::prepare(trip,adj,targets,due);
        int trim_attempts=0,trim_wins=0;
        int run=1;
#endif
#ifndef AHC036_SEED_PCT
#define AHC036_SEED_PCT 28
#endif
#ifdef AHC036_FEEDBACK
        const auto portfolio=due-chrono::milliseconds(AHC036_BUDGET_MS*(100-AHC036_SEED_PCT)/100);
#else
        const auto portfolio=due;
#endif
''')
s=s.replace('for(int attempt=1;Clock::now()<due;++attempt){','''for(int attempt=1;Clock::now()<portfolio;++attempt){
#ifdef AHC036_FIXED
            if(attempt>8)break;
#elif defined(AHC036_FIXED_LAYOUTS)
            if(attempt>AHC036_FIXED_LAYOUTS)break;
#endif''')
s=s.replace('            auto alt=frontier::alternative(attempt,trip,adj,targets);','''#ifdef AHC036_TRIM
            bool use_trim=attempt>1&&attempt%AHC036_TRIM!=0&&!trims.options.empty();
            std::vector<int> alt;
            if(use_trim){
                int k=trim_attempts%trims.options.size();
                alt=trim::alternative(trim_attempts++,trip,trims.options[k],targets,trims.keep[k]);
            }else alt=frontier::alternative(run++,trip,adj,targets);
#else
            auto alt=frontier::alternative(attempt,trip,adj,targets);
#endif''')
s=s.replace('            if(r.signals<best.signals){best=std::move(r);metrics.chosen=attempt+1;}','''            if(r.signals<best.signals){best=std::move(r);metrics.chosen=attempt+1;
#ifdef AHC036_TRIM
                trim_wins+=use_trim;
#endif
            }''')
s=s.replace('        }\n    }\n    for(int i=0;i<trip.la;', '''        }
#if defined(AHC036_TRIM) && defined(AHC036_STATS)
        cerr<<"Trim = "<<trim_attempts<<" "<<trim_wins;
        for(const auto& a:trims.keep)cerr<<" "<<count(a.begin(),a.end(),0);
        cerr<<'\\n';
#endif
    }
    for(int i=0;i<trip.la;''')
s=s.replace('    for(int i=0;i<trip.la;++i)cout', '''#ifdef AHC036_FEEDBACK
    obs.starting=best.signals;
    std::mt19937 patch_rng(836120395);
    int a=metrics.layouts+1,lane=0;
    auto can=[&](){return Clock::now()<due;};
#ifdef AHC036_FIXED
    auto patch_due=Clock::time_point::max();
    can();
#else
    auto patch_due=due;
#endif
    while(
#ifdef AHC036_FIXED
          lane<AHC036_FIXED
#else
          can()
#endif
    ){
        ++lane;
        if(trip.la-trip.n<trip.lb || lane%4==0){
            auto alt=frontier::alternative(a++,trip,adj,targets);
            auto result=frontier::plan_trip(adj,targets,std::move(alt),trip.lb,patch_due);
            if(result.signals==frontier::invalid)break;
            ++obs.extras;
            if(result.signals<best.signals) best=std::move(result);
        }else if(!feedback::run_patch(trip,adj,targets,best,patch_due,patch_rng,obs,AHC036_FEEDBACK>=2)) {
            auto alt=frontier::alternative(a++,trip,adj,targets);
            auto result=frontier::plan_trip(adj,targets,std::move(alt),trip.lb,patch_due);
            if(result.signals==frontier::invalid)break;
            ++obs.extras;
            if(result.signals<best.signals) best=std::move(result);
        }
    }
    obs.ending=best.signals;
#endif
#ifdef AHC036_SPLICE
    splice::Ch joined;
    splice::optimize(best,trip.n,trip.lb,end,joined);
#endif
    for(int i=0;i<trip.la;++i)cout''')
s=s.replace('        <<\' \'<<metrics.base_signals<<\'\\n\';','''        <<' '<<metrics.base_signals<<'\\n';
#ifdef AHC036_FEEDBACK
    cerr<<"Feedback = "<<obs.starting<<" "<<obs.ending<<" "<<obs.rounds<<" "<<obs.proposals<<" "
        <<obs.patched<<" "<<obs.accepted<<" "<<obs.extras<<" "<<obs.usec<<" "<<obs.slow_usec<<" "
        <<obs.dropped<<"\\n";
#endif
#ifdef AHC036_SPLICE
    cerr<<"Splice = "<<joined.value<<" "<<joined.next<<" "<<joined.fit<<" "<<joined.tested<<"\\n";
#endif''')
(P/'route_feedback.cpp').write_text(s)
