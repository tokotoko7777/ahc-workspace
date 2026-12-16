#!/usr/bin/env python3
"""Exact secondary-root veto only for complete promising primary proposals."""
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'frozen14.cpp').read_text()
def edit(a,b):
 global s
 if a.startswith('        change_load(load,p)'):
  i=s.rfind(a);assert i>s.index('namespace floor17 {');s=s[:i]+b+s[i+len(a):];return
 assert s.count(a)==1,(s.count(a),a)
 s=s.replace(a,b)
edit('namespace floor17 {\nstruct Floor','''#ifndef AHC017_SENTINEL
#define AHC017_SENTINEL 1
#endif
namespace floor17 {
struct SentinelStats{int tried=0,negative=0,veto=0,init=0,changed=0,resample=0;} sentinel;
struct Floor''')
a='''    auto open=[&](int day,int e)->const Floor&{'''
b='''    constexpr int sent=4;
    std::array<int,sent> ids{};ids.fill(-1);
    std::vector<Tree> watch(AHC017_SENTINEL?r.d*sent:0);
    std::vector<::Patch> witness(AHC017_SENTINEL?2*sent:0);
    bool watch_live=false;
    auto init_sentinel=[&]{
        watch_live=false;
        std::vector<std::pair<int,int>> pool;
        for(int v=0;v<g.n;++v)if(!rot17::participated.taken[v]){
            int near=INF_D;
            for(int i=0;i<n;++i)near=std::min(near,rot17::square(xy[sites.source[i]],xy[v]));
            pool.emplace_back(near,v);
        }
        for(int i=0;i<sent;++i){
            if(pool.empty())return;
            auto it=std::max_element(pool.begin(),pool.end());
            const int root=it->second;ids[i]=root;pool.erase(it);
            for(auto& [near,v]:pool)near=std::min(near,rot17::square(xy[root],xy[v]));
            for(int d=0;d<r.d;++d){
                if(SearchClock::now()>=stop||!sys.initialize(watch[d*sent+i],root,d))return;
                ++sentinel.init;
            }
            rot17::participated.taken[root]=true;
        }
        watch_live=true;
    };
    if constexpr(AHC017_SENTINEL)init_sentinel();
    auto consult=[&](const int* day,const int* opens,const int* closes,I64 primary){
        if(!watch_live)return true;
        ++sentinel.tried;
        I64 exact=0;
        for(int j=0;j<2;++j)for(int i=0;i<sent;++i){
            const auto& prior=watch[day[j]*sent+i];auto& z=witness[j*sent+i];
            sparse17::ledger(sys,prior,day[j],opens[j],closes[j],z,stats.update);
            if(!z.connected){++sentinel.veto;return false;}
            exact+=z.sum-prior.sum;sentinel.changed+=z.changed;
        }
        sentinel.negative+=exact<0;
        // The two estimates have distinct weights and are converted to
        // comparable per-root scales. Positive combined value is only a veto
        // (the original strictly positive sampled moves are already rejected).
        const bool reject=primary*sent+exact*g.n>0;
        sentinel.veto+=reject;
        if(AHC017_SENTINEL==1&&reject)return false;
        for(int j=0;j<2;++j)for(int i=0;i<sent;++i)
            sys.commit(watch[day[j]*sent+i],witness[j*sent+i]);
        return true;
    };
'''+a
edit(a,b)
edit('''        x[e]=best_day;
        ++dest17::stats.winner;''','''        x[e]=best_day;
        if constexpr(AHC017_SENTINEL){
            int when[]{da,best_day},openings[]{e,-1},closings[]{-1,e};
            if(!consult(when,openings,closings,best_delta)){x[e]=da;return;}
        }
        ++dest17::stats.winner;''')
edit('''                best=x;
            }
        }
        const bool guided=AHC017_GUIDE&&selection.next()%100<AHC017_GUIDE;
        const bool joint''','''                best=x;
            }
            if constexpr(AHC017_SENTINEL==3){++sentinel.resample;init_sentinel();}
        }
        const bool guided=AHC017_GUIDE&&selection.next()%100<AHC017_GUIDE;
        const bool joint''')
edit('''        change_load(load,p);++stats.accepted;cost+=delta;price.delta_guided+=guided?-delta:0;
        bundle17::Set edits;''','''        if constexpr(AHC017_SENTINEL)if(!consult(date,opens,closes,delta)){undo_move(x,p);continue;}
        change_load(load,p);++stats.accepted;cost+=delta;price.delta_guided+=guided?-delta:0;
        bundle17::Set edits;''')
edit('''    const auto& d=dest17::stats;''','''    const auto& sentinel=floor17::sentinel;
    std::cerr<<"sentinel_trials="<<sentinel.tried<<" sentinel_negative="<<sentinel.negative
             <<" sentinel_veto="<<sentinel.veto<<" sentinel_init="<<sentinel.init
             <<" sentinel_changed="<<sentinel.changed<<" sentinel_resample="<<sentinel.resample<<' ';
    const auto& d=dest17::stats;''')
s=s.replace('if(AHC017_SENTINEL==1&&reject)', 'if(AHC017_SENTINEL!=2&&reject)')
(p/'engine-paired-sentinels.cpp').write_text(s)
