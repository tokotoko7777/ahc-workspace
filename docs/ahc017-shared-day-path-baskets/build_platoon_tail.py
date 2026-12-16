#!/usr/bin/env python3
"""Mix a wide structural repair with an exact shared-day tail on still-open edges."""
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'engine-platoon.cpp').read_text()
a='namespace platoon17 {'
assert s.count(a)==1
s=s.replace(a,'''#ifndef AHC017_PLATOON_TAIL
#define AHC017_PLATOON_TAIL 0
#endif
'''+a)
a='bool use_monotone,Evaluate evaluate){'
assert s.count(a)==1
s=s.replace(a,'bool use_monotone,Evaluate evaluate,I64 threshold=0){')
a='if(trial.value>=0){++profile.provable;return trial;}'
assert s.count(a)==1
s=s.replace(a,'if(trial.value>=threshold){++profile.provable;return trial;}')
a='    assert(false);return -1;'
assert s.count(a)==1
s=s.replace(a,'    return -1;')
a='''    bool live_stats=true;
    // Starting from the relaxed graph'''
b='''    bool live_stats=true;
    bool compact_days=false;
    // Starting from the relaxed graph'''
assert s.count(a)==1
s=s.replace(a,b)
s=s.replace('old.data()+d*sites.count,w.edge[k]','old.data()+(compact_days?j:d)*sites.count,w.edge[k]')
s=s.replace('const auto& tree=old[d*sites.count+i];','const auto& tree=old[(compact_days?j:d)*sites.count+i];')
a='const auto& sr=old[d*sites.count+i];'
assert s.count(a)==1
s=s.replace(a,'const auto& sr=old[(compact_days?j:d)*sites.count+i];')
a='''    update=0,rerouted=0,greedy=0,connections=0;I64 gain=0;} met;'''
b='''    update=0,rerouted=0,greedy=0,connections=0,tail_attempt=0,tail_done=0,tail_join=0,tail_evals=0,tail_cert=0;I64 gain=0;} met;'''
assert s.count(a)==1
s=s.replace(a,b)
a='''    std::vector<::Patch> cand,saved;'''
b='''    std::vector<::Patch> cand,saved,tail_saved;'''
assert s.count(a)==1
s=s.replace(a,b)
a='''    explicit Live(int n):current(AHC017_PLATOON?3*n:0),cand(AHC017_PLATOON?n:0),saved(AHC017_PLATOON?n:0) {}'''
b='''    explicit Live(int n):current(AHC017_PLATOON?3*n:0),cand(AHC017_PLATOON?n:0),saved(AHC017_PLATOON?n:0),
        tail_saved(AHC017_PLATOON_TAIL?3*n:0) {}'''
assert s.count(a)==1
s=s.replace(a,b)
a='''        for(int p=0;p<count;++p){
            if(expired()){++met.abort;restore();return false;}
            const int k=insertion[p],e=edge[k];'''
b='''        for(int p=0;p<count;++p){
            if(expired()){++met.abort;restore();return false;}
            if constexpr(AHC017_PLATOON_TAIL)if(count-p==4){
                ++met.tail_attempt;
                share17::Window w;
                w.n=4;w.q=nd;
                for(int j=0;j<4;++j)w.edge[j]=edge[insertion[p+j]];
                for(int j=0;j<nd;++j){
                    w.date[j]=days[j];w.allowed[j]=w.full();w.room[j]=cap[j];
                }
                share17::Plan exact_tail;
                bool done=false;
                {
                    share17::WindowTransaction tx(w,x);
                    share17::LocalCost part{sys,sites,w,current,tx,stats.update,stop,!AHC017_FIXED_PROPOSALS,false,true};
                    auto costs=part.init();
                    exact_tail=share17::refine(w,costs,w.n,24,true,[&](int d,unsigned mask){
                        ++met.tail_evals;
                        return part.value(d,mask,nullptr,&costs);
                    },share17::INF);
                    if(exact_tail.value<share17::INF){
                        I64 verified=0;done=true;
                        for(int j=0;j<nd;++j)if(exact_tail.group[j]){
                            auto z=part.value(j,exact_tail.group[j],tail_saved.data()+sites.count*j);
                            if(!z){done=false;break;}
                            assert(*z<share17::INF);
                            verified+=*z;
                        }
                        if(done)assert(verified==exact_tail.value);
                    }
                }
                if(done){
                    ++met.tail_done;
                    for(int j=0;j<nd;++j)if(exact_tail.group[j]){
                        const int count=__builtin_popcount(exact_tail.group[j]);
                        cap[j]-=count;assert(cap[j]>=0);
                        met.tail_join+=count>1;
                        for(unsigned b=exact_tail.group[j];b;b=b-1&b){
                            const int at=insertion[p+__builtin_ctz(b)];
                            result[at]=x[edge[at]]=days[j];
                        }
                        for(int i=0;i<sites.count;++i)sys.commit(current[j*sites.count+i],tail_saved[j*sites.count+i]);
                    }
                    relative+=exact_tail.value;break;
                }
                if(expired()){++met.abort;restore();return false;}
            }
            const int k=insertion[p],e=edge[k];'''
assert s.count(a)==1
s=s.replace(a,b).replace('b;b=b-1&b','b;b&=b-1')
a='''<<" platoon_trials="<<pl.greedy<<" platoon_cluster="<<pl.rerouted<<" platoon_gain="<<pl.gain<<' ';'''
b='''<<" platoon_trials="<<pl.greedy<<" platoon_cluster="<<pl.rerouted<<" platoon_gain="<<pl.gain
             <<" platoon_tail_try="<<pl.tail_attempt<<" platoon_tail_done="<<pl.tail_done
             <<" platoon_tail_join="<<pl.tail_join<<" platoon_tail_evals="<<pl.tail_evals<<' ';'''
assert s.count(a)==1
s=s.replace(a,b)
(p/'engine-platoon-tail.cpp').write_text(s)
