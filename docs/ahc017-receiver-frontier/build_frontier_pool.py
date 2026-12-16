#!/usr/bin/env python3
"""Fixed-window shortlist alternatives. They never modify the solver under test."""
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'engine-frontier-speed.cpp').read_text()
def put(a,b):
 global s
 assert s.count(a)==1,(s.count(a),a)
 s=s.replace(a,b)
put('#ifndef AHC017_FRONTIER_SPEED\n','''#ifndef AHC017_FRONTIER_POOL
#define AHC017_FRONTIER_POOL 0
#endif
#ifndef AHC017_FRONTIER_SPEED
''')
put('''same_rootcalls=0,root_order_skips=0,leaf_bounds=0;''','''same_rootcalls=0,root_order_skips=0,leaf_bounds=0,
        pool_rows=0,pool_before=0,pool_checked=0,pool_equal=0,pool_equal_profit=0,pool_real_profit=0;''')
put('''    I64 accumulated=0,elapsed_ns=0;''','''    I64 accumulated=0,elapsed_ns=0,pool_loss=0;''')
put('''        I64 stop_cost,Score&& score,int variant) {''','''        I64 stop_cost,Score&& score,int variant,const int* prefer=nullptr) {''')
put('''    Outcome answer{stop_cost,0};''','''    if constexpr(AHC017_FRONTIER_POOL)if(prefer){
        unsigned allow[32]{};
        auto add_shared=[&](int d){if(d>=0)allow[d]=(1u<<(menu+1))-1;};
        add_shared(prefer[0]);add_shared(prefer[1]);
        // Preserve the old two-day no-victim domain exactly while adding
        // spatially much cheaper dates independently for each subset.
        std::array<int,32> order{};
        auto rank=[&](int d,int b) {
            if(AHC017_FRONTIER_POOL==1)return std::pair(hint[d][b],value[d][b]);
            return std::pair(value[d][b],hint[d][b]);
        };
        if constexpr(AHC017_FRONTIER_POOL==1){
            // Union of independent singleton destinations. Unlike a shared
            // global shortlist, split assignments can use different receivers.
            for(int m=1;m<=int(menu);m*=2){
                int z=0;
                for(int d=0;d<r.d;++d)if(value[d][m]<bad&&!allow[d])order[z++]=d;
                const int keep=std::min(2,z);
                std::partial_sort(order.begin(),order.begin()+keep,order.begin()+z,[&](int a,int b){return rank(a,m)<rank(b,m);});
                for(int i=0;i<keep;++i)add_shared(order[i]);
            }
        }else{
            // Select per (day, subset), not an entire allowed day. This
            // leaves few rows while allowing all ways to partition the bundle.
            for(int m=1;m<=int(menu);++m){
                int z=0;
                for(int d=0;d<r.d;++d)if(value[d][m]<bad&&!(allow[d]>>m&1u))order[z++]=d;
                const int keep=std::min(AHC017_FRONTIER_POOL==2?2:4,z);
                std::partial_sort(order.begin(),order.begin()+keep,order.begin()+z,[&](int a,int b){return rank(a,m)<rank(b,m);});
                for(int i=0;i<keep;++i)allow[order[i]]|=1u<<m;
            }
        }
        for(int d=0;d<r.d;++d)for(int m=1;m<=int(menu);++m)if(value[d][m]<bad){
            ++c.pool_before;
            if(!(allow[d]>>m&1u)){done[d][m]=true;value[d][m]=bad;}
            else ++c.pool_rows;
        }
    }
    Outcome answer{stop_cost,0};''')
put('''          },AHC017_FRONTIER>=4?AHC017_FRONTIER-3:AHC017_FRONTIER);''','''          },AHC017_FRONTIER>=4?AHC017_FRONTIER-3:AHC017_FRONTIER,p.release_local.data());''')
put('''            assert(fast.cost==wide);
            ++frontieraudit17::prof.oracle_checks;''','''            if constexpr(AHC017_FRONTIER_POOL){
                assert(fast.cost>=wide);
                auto& cc=frontieraudit17::prof;++cc.pool_checked;
                cc.pool_equal+=fast.cost==wide;
                cc.pool_equal_profit+=fast.cost==wide&&wide<source;
                cc.pool_real_profit+=wide<source;
                cc.pool_loss+=fast.cost-wide;
            }else assert(fast.cost==wide);
            ++frontieraudit17::prof.oracle_checks;''')
put('''<<" frontier_lb_terms="<<fa.leaf_bounds<<" frontier_ns="<<fa.elapsed_ns<<' ';''','''<<" frontier_lb_terms="<<fa.leaf_bounds<<" frontier_ns="<<fa.elapsed_ns
             <<" frontier_pool_rows="<<fa.pool_rows<<" frontier_pool_before="<<fa.pool_before
             <<" frontier_pool_checked="<<fa.pool_checked<<" frontier_pool_equal="<<fa.pool_equal
             <<" frontier_pool_equal_profit="<<fa.pool_equal_profit<<" frontier_pool_real_profit="<<fa.pool_real_profit
             <<" frontier_pool_loss="<<fa.pool_loss<<' ';''')
(p/'engine-frontier-pool.cpp').write_text(s)
