#!/usr/bin/env python3
"""Disjoint fixed-work arms: cached incident costs or iterative min-plus day tree."""
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'engine-frontier-shadow.cpp').read_text()
def put(a,b):
 global s
 assert s.count(a)==1,(s.count(a),a)
 s=s.replace(a,b)
put('#ifndef AHC017_FRONTIER\n', (p/'day_partition_tree.inc').read_text()+'''
#ifndef AHC017_FRONTIER_SPEED
#define AHC017_FRONTIER_SPEED 0
#endif
#ifndef AHC017_FRONTIER
''')
put('''    I64 accumulated=0;
} prof;''','''    I64 accumulated=0,elapsed_ns=0;
} prof;''')
put('''    ++c.calls;
    for(int d=0;d<r.d;++d) {''','''    ++c.calls;
    const auto begin=SearchClock::now();
    for(int d=0;d<r.d;++d) {''')
put('''            if(!affected)continue;
            // Each distinct chosen-tree child represents one distinct''','''            if(!affected)continue;
            int common[3]{INF_D,INF_D,INF_D};
            int offered[3][3]{{INF_D,INF_D,INF_D},{INF_D,INF_D,INF_D},{INF_D,INF_D,INF_D}};
            if constexpr(AHC017_FRONTIER_SPEED&1)if(variant>=2){
                for(unsigned t0=affected;t0;t0&=t0-1){
                    const int k=__builtin_ctz(t0),v=child[k];
                    for(int i=g.off[v];i<g.off[v+1];++i){
                        const auto ar=g.adj[i];if(x[ar.id]==d)continue;
                        const int score=t.dist[ar.to]+ar.w;
                        int j=0;for(;j<n&&ar.id!=edges[j];++j){};
                        int& best=j<n?offered[k][j]:common[k];best=std::min(best,score);
                    }
                }
            }
            // Each distinct chosen-tree child represents one distinct''')
put('''                        int best=INF_D;
                        for(int i=g.off[v];i<g.off[v+1];++i){''','''                        int best=INF_D;
                        if constexpr(AHC017_FRONTIER_SPEED&1){
                            best=common[k];
                            for(unsigned open=menu^b;open;open&=open-1)
                                best=std::min(best,offered[k][__builtin_ctz(open)]);
                        }else for(int i=g.off[v];i<g.off[v+1];++i){''')
put('''    Outcome answer{stop_cost,0};
    for(;;){
        ++c.loops;
        const auto lower=day_partition::minimum(value,static_cast<unsigned>(r.d),menu,bad);''','''    Outcome answer{stop_cost,0};
    day_partition::Tree<I64> mix(bad);
    if constexpr(AHC017_FRONTIER_SPEED&2)mix.initialize(value,r.d,menu);
    for(;;){
        ++c.loops;
        const auto lower=(AHC017_FRONTIER_SPEED&2)?mix.best():day_partition::minimum(value,static_cast<unsigned>(r.d),menu,bad);''')
put('''            if(other.cost>=stop_cost){done[d][b]=true;value[d][b]=bad;++c.root_order_skips;continue;}''','''            if(other.cost>=stop_cost){
                done[d][b]=true;value[d][b]=bad;++c.root_order_skips;
                if constexpr(AHC017_FRONTIER_SPEED&2)mix.update(d,value[d]);
                continue;
            }''')
put('''            if((j&b)==unsigned(b)&&!done[d][j])value[d][j]=std::max(value[d][j],y);
    }
    c.roots+=answer.roots;return answer;''','''            if((j&b)==unsigned(b)&&!done[d][j])value[d][j]=std::max(value[d][j],y);
        if constexpr(AHC017_FRONTIER_SPEED&2)mix.update(d,value[d]);
    }
    c.elapsed_ns+=std::chrono::duration_cast<std::chrono::nanoseconds>(SearchClock::now()-begin).count();
    c.roots+=answer.roots;return answer;''')
put('''<<" frontier_lb_terms="<<fa.leaf_bounds<<' ';''','''<<" frontier_lb_terms="<<fa.leaf_bounds<<" frontier_ns="<<fa.elapsed_ns<<' ';''')
(p/'engine-frontier-speed.cpp').write_text(s)
