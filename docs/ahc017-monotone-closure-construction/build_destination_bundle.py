#!/usr/bin/env python3
"""Re-use exact source-opening trees while evaluating multiple legal destination closures."""
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'cache_only.cpp').read_text()
key='namespace floor17 {\nstruct Floor'
assert s.count(key)==1
s=s.replace(key,'''#ifndef AHC017_DESTS
#define AHC017_DESTS 0
#endif
#ifndef AHC017_DEST_RATE
#define AHC017_DEST_RATE 4
#endif
#ifndef AHC017_DEST_CACHE
#define AHC017_DEST_CACHE 1
#endif
namespace dest17 {
struct Profile {int selected=0,scanned=0,visits=0,skips=0,winner=0,alternative=0,source_runs=0,repeat=0,score_reuse=0;} stats;
}
namespace floor17 {
struct Floor''')
lo=s.index('namespace floor17 {\nstruct Floor');hi=s.index('#ifndef AHC017_NO_MAIN',lo)
t=s[lo:hi]
def put(a,b):
 global t
 assert t.count(a)==1,(a,t.count(a))
 t=t.replace(a,b)
put('''    std::vector<::Patch> patch(2*n);''','''    std::vector<::Patch> patch(2*n);
    std::vector<::Patch> trial(AHC017_DESTS?n:0), saved(AHC017_DESTS?n:0);''')
put('''    I64 cost=stats.sampled_before;
    for(;AHC017_FIXED_PROPOSALS''','''    I64 cost=stats.sampled_before;
    SearchRng destinations{0xa7a9023cdf52c991uLL};
    auto expand=[&](const Proposal& seed,bool guided){
        assert(!seed.swap&&seed.da!=seed.db&&load[seed.db]<r.k);
        ++dest17::stats.selected;
        std::array<int,10> days{};
        int n_days=1;days[0]=seed.db;
        const int da=seed.da,e=seed.a;
        struct Day{int d;I64 v;};
        std::vector<Day> offered;
        if constexpr(AHC017_DESTS>1){
            for(int d=0;d<r.d;++d)if(d!=da&&d!=seed.db&&load[d]<r.k){
                I64 danger=guide.close_risk(d,e);
                if constexpr(AHC017_DESTS>=4)
                    danger=danger*std::max(1,load[d])/(r.k+1);
                offered.push_back({d,danger});++dest17::stats.scanned;
            }
            auto n=std::min(int(offered.size()),AHC017_DESTS-1);
            std::partial_sort(offered.begin(),offered.begin()+n,offered.end(),[](Day a,Day b){return std::pair(a.v,a.d)<std::pair(b.v,b.d);});
            for(int i=0;i<n;++i)days[n_days++]=offered[i].d;
        }
        I64 a_delta=0;
        auto source=[&](int db){
            x[e]=db;a_delta=0.;
            ++dest17::stats.source_runs;
            for(int i=0;i<n;++i){
                auto& old=cache[da*n+i];
                auto& rep=patch[2*i];
                sparse17::ledger(sys,old,da,e,-1,rep,stats.update);
                assert(rep.connected&&rep.sum<=old.sum);
                a_delta+=I64(sites.weight[i])*(rep.sum-old.sum);
            }
        };
        if constexpr(AHC017_DEST_CACHE==1)source(seed.db);
        I64 best_delta=std::numeric_limits<I64>::max();int best_day=-1;
        for(int slot=0;slot<n_days;++slot){
            if(slot&& !AHC017_FIXED_PROPOSALS&&SearchClock::now()+std::chrono::milliseconds(3)>=stop)break;
            const int db=days[slot];++dest17::stats.visits;
            if constexpr(AHC017_DEST_CACHE==0)source(db);
            // Same induced source graph for every db != da; source patches
            // and exact weighted source delta are unchanged as x[e] varies.
            else if(slot)++dest17::stats.score_reuse;
            x[e]=db;
            I64 value=a_delta;
            bool ok=true;
            for(int i=0;i<n;++i){
                auto& old=cache[db*n+i];
                auto& rep=trial[i];
                sparse17::ledger(sys,old,db,-1,e,rep,stats.update);
                if(!rep.connected){ok=false;++stats.bad;break;}
                assert(rep.sum>=old.sum);
                value+=I64(sites.weight[i])*(rep.sum-old.sum);
                if(value>0||value>best_delta){ok=false;++dest17::stats.skips;break;}
            }
            if(ok&&value<best_delta){
                best_delta=value;best_day=db;
                trial.swap(saved);
            }
        }
        if(best_day<0||best_delta>0||(best_delta==0&&(rng.next()&3)!=0)){x[e]=da;return;}
        if constexpr(AHC017_DEST_CACHE==0)source(best_day);
        x[e]=best_day;
        ++dest17::stats.winner;dest17::stats.alternative+=best_day!=seed.db;
        I64 verify=0;
        for(int i=0;i<n;++i){
            auto& left=cache[da*n+i];
            auto& right=cache[best_day*n+i];
            verify+=I64(sites.weight[i])*(patch[2*i].sum-left.sum+saved[i].sum-right.sum);
            sys.commit(left,patch[2*i]);
            sys.commit(right,saved[i]);
        }
        assert(verify==best_delta);
        ++timestamp[da];++timestamp[best_day];
        --load[da];++load[best_day];
        bundle17::Set set;set.add(e,da,best_day);index.move(set);
        ++stats.accepted;price.delta_guided+=guided?-best_delta:0;
        cost+=best_delta;if(best_delta<0)best=x;
    };
    for(;AHC017_FIXED_PROPOSALS''')
put('''        ++stats.checked;price.guided+=guided;
        int date[2]''','''        ++stats.checked;price.guided+=guided;
        if constexpr(AHC017_DESTS)if(!p.swap&&(AHC017_DESTS==1||destinations.next()%AHC017_DEST_RATE==0)){
            expand(p,guided);continue;
        }
        int date[2]''')
s=s[:lo]+t+s[hi:]
a='''    std::uint64_t hash=1469598103934665603ULL;'''
assert s.count(a)==1
s=s.replace(a,'''    const auto& d=dest17::stats;
    std::cerr<<"dest_batches="<<d.selected<<" dest_scanned="<<d.scanned<<" dest_visit="<<d.visits
             <<" dest_skips="<<d.skips<<" dest_win="<<d.winner<<" dest_alt="<<d.alternative
             <<" dest_source="<<d.source_runs<<" dest_reuse="<<d.score_reuse<<' ';
'''+a)
(p/'engine-destination-bundle.cpp').write_text(s)
