#!/usr/bin/env python3
"""Reuse exact local stage rows without changing the broad candidate domain."""
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'engine-frontier-restart.cpp').read_text()
def put(a,b):
 global s
 assert s.count(a)==1,(s.count(a),a)
 s=s.replace(a,b)
put('#ifndef AHC017_FRONTIER_LIVE\n','''#ifndef AHC017_FRONTIER_REUSE
#define AHC017_FRONTIER_REUSE 0
#endif
#ifndef AHC017_FRONTIER_LIVE
''')
put('''    I64 accumulated=0,elapsed_ns=0,pool_loss=0;''','''    int reused=0,skipped=0;
    I64 accumulated=0,elapsed_ns=0,pool_loss=0;''')
put('''int variant,const int* prefer=nullptr,TP deadline=TP{})''','''int variant,const int* prefer=nullptr,TP deadline=TP{},const I64 (*cache)[8]=nullptr)''')
put('''    Outcome answer{stop_cost,0};''','''    // Seed exact old rows only after forming the planned candidate domain.
    // Thus shortlist ranking is identical even if several assignments tie.
    if(cache)for(int d=0;d<r.d;++d)for(int b=1;b<=int(menu);++b)if(cache[d][b]>=0){
        if(done[d][b]){++c.skipped;continue;}
        assert(cache[d][b]>=value[d][b]);
        done[d][b]=true;value[d][b]=cache[d][b];++c.reused;
        if(value[d][b]<bad)for(unsigned mask=1;mask<=menu;++mask)
            if((mask&b)==unsigned(b)&&!done[d][mask])
                value[d][mask]=std::max(value[d][mask],value[d][b]);
    }
    Outcome answer{stop_cost,0};''')
put('''    int tries=0,chosen=0,committed=0,cut=0,deadline=0,roots=0,moved=0,staged=0;''','''    int tries=0,chosen=0,committed=0,cut=0,deadline=0,roots=0,moved=0,staged=0,
        exact_source_reuse=0,exact_row_reuse=0;''')
put('''I64 current_gain,TP until) {''','''I64 current_gain,TP until,const Window* window=nullptr,const Table* quote=nullptr) {''')
put('''    ::Patch z;UpdateStats stats;
    for(int i=0;i<s.count;++i){''','''    ::Patch z;UpdateStats stats;
    const bool source_cached=(AHC017_FRONTIER_REUSE&1)&&window&&quote&&
       window->date[0]==src&&(*quote)[0][0].known;
    if(source_cached){
        outgoing=-(*quote)[0][0].exact;
        assert(outgoing>=0);++st.exact_source_reuse;
    }else for(int i=0;i<s.count;++i){''')
put('''    const auto selected=frontieraudit17::compute(r,s,sys.g,t,x,load,p.release_edges.data(),n,src,''','''    I64 seed[32][8];
    const bool has_rows=(AHC017_FRONTIER_REUSE&2)&&window&&quote;
    if(has_rows){
        for(int d=0;d<r.d;++d)std::fill_n(seed[d],8,-1);
        for(int j=1;j<window->q;++j){
            const int d=window->date[j]; const int previous=window->old[j];
            if(previous&menu)continue;  // all release edges originated on source
            for(int b=1;b<=menu;++b){
                const auto& entry=(*quote)[j][previous|b];
                if(entry.known){
                    assert(entry.exact>=0);
                    seed[d][b]=std::min(recvupper17::bad,entry.exact);++st.exact_row_reuse;
                }
            }
        }
    }
    const auto selected=frontieraudit17::compute(r,s,sys.g,t,x,load,p.release_edges.data(),n,src,''')
put('''      },2,p.release_local.data(),until);''','''      },2,p.release_local.data(),until,has_rows?seed:nullptr);''')
put('''                    stop-std::chrono::milliseconds(5));''','''                    stop-std::chrono::milliseconds(5),&w,&t);''')
put('''<<" frontier_live_ns="<<live.ns<<' ';''','''<<" frontier_live_ns="<<live.ns<<" frontier_live_source_reused="<<live.exact_source_reuse
             <<" frontier_live_row_candidates="<<live.exact_row_reuse<<' ';''')
put('''<<" frontier_pool_loss="<<fa.pool_loss<<' ';''','''<<" frontier_pool_loss="<<fa.pool_loss<<" frontier_rows_reused="<<fa.reused
             <<" frontier_rows_reused_skip="<<fa.skipped<<' ';''')
(p/'engine-frontier-reuse.cpp').write_text(s)
