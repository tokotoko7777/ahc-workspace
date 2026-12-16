#!/usr/bin/env python3
"""Versioned closure-only prefix bounds. Recalculate only if the saved winner will commit."""
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'engine-destination-bound.cpp').read_text()
a="namespace dest17 {\nstruct Profile"
assert s.count(a)==1
s=s.replace(a,(p/'destination_prefix.inc').read_text()+'\n'+a)
lo=s.index('namespace floor17 {\nstruct Floor');hi=s.index('#ifndef AHC017_NO_MAIN',lo)
t=s[lo:hi]
def put(a,b):
 global t
 assert t.count(a)==1,(a,t.count(a))
 t=t.replace(a,b)
put('''    std::vector<Floor> aux(r.m);''','''    std::vector<Floor> aux(r.m);
    std::vector<dstprefix17::Value> target_cache(AHC017_DEST_PREFIX?r.m*r.d:0);''')
put('''        I64 best_delta=std::numeric_limits<I64>::max();int best_day=-1;''','''        I64 best_delta=std::numeric_limits<I64>::max();int best_day=-1;
        bool need_materialize=false;''')
put('''            x[e]=db;
            I64 value=a_delta;
            bool ok=true;
            for(int i=0;i<n;++i){''','''            x[e]=db;
            I64 value=a_delta;
            bool ok=true;
            int from=0;
            dstprefix17::Value* memo=nullptr;
            if constexpr(AHC017_DEST_PREFIX){
                memo=&target_cache[e*r.d+db];
                if(memo->epoch!=timestamp[db])*memo={timestamp[db],0,0,0};
                else if(memo->done||memo->disconnected)++dstprefix17::stat.hit;
                if(memo->disconnected||a_delta+memo->sum>0||a_delta+memo->sum>best_delta){
                    ++dstprefix17::stat.shortcuts;continue;
                }
                if(AHC017_DEST_PREFIX>=2){
                    from=memo->done;value+=memo->sum;
                    if(from==n)++dstprefix17::stat.exact_return;
                }
            }
            for(int i=from;i<n;++i){''')
put('''                sparse17::ledger(sys,old,db,-1,e,rep,stats.update);
                if(!rep.connected){ok=false;++stats.bad;break;}
                assert(rep.sum>=old.sum);
                value+=I64(sites.weight[i])*(rep.sum-old.sum);''','''                sparse17::ledger(sys,old,db,-1,e,rep,stats.update);
                if(!rep.connected){
                    if constexpr(AHC017_DEST_PREFIX)memo->disconnected=1;
                    ok=false;++stats.bad;break;
                }
                assert(rep.sum>=old.sum);
                value+=I64(sites.weight[i])*(rep.sum-old.sum);
                if constexpr(AHC017_DEST_PREFIX)if(i>=memo->done){
                    assert(i==memo->done);
                    memo->sum=value-a_delta;memo->done=i+1;
                    ++dstprefix17::stat.steps;
                }''')
put('''                best_delta=value;best_day=db;
                trial.swap(saved);''','''                best_delta=value;best_day=db;need_materialize=from>0;
                trial.swap(saved);''')
put('''        x[e]=best_day;
        ++dest17::stats.winner;''','''        x[e]=best_day;
        if constexpr(AHC017_DEST_PREFIX>=2)if(need_materialize){
            dstprefix17::stat.rebuild+=n;
            // Rebuild all patches. Unused trial slots can otherwise contain
            // a scratch patch from a different target or a previous edge.
            for(int i=0;i<n;++i){
                auto& old=cache[best_day*n+i];
                sparse17::ledger(sys,old,best_day,-1,e,saved[i],stats.update);
                assert(saved[i].connected);
            }
        }
        ++dest17::stats.winner;''')
s=s[:lo]+t+s[hi:]
a='    const auto& d=dest17::stats;'
assert s.count(a)==1
s=s.replace(a,'''    const auto& dp=dstprefix17::stat;
    std::cerr<<"dstpx_hit="<<dp.hit<<" dstpx_skip="<<dp.shortcuts<<" dstpx_cached="<<dp.exact_return
             <<" dstpx_rerun="<<dp.rebuild<<" dstpx_write="<<dp.steps<<' ';
'''+a)
(p/'engine-destination-prefix.cpp').write_text(s)
