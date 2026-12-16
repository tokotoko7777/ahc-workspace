'''Offline fixed-work exploratory scan; not a solver nor used for ranking.'''
from pathlib import Path
import argparse
p=argparse.ArgumentParser()
p.add_argument('source',type=Path);p.add_argument('out',type=Path)
a=p.parse_args()
s=a.source.read_text()
def put(old,new):
 global s
 assert s.count(old)==1,old
 s=s.replace(old,new)
i=s.index('            p.apply(x);slots.move(p);')
assert s.count('            p.apply(x);slots.move(p);')==1
s=s[:i]+'''            // Forensic exact all-source pricing on a fixed proposal trace.
            // A separate RNG is unnecessary: rate restriction is deterministic
            // and cannot affect accepted proposals when fixed work completes.
            if(trace_used<9&&((stats.accepted%2)==0||n==3)){
                const int ghost_cap=12;
                Sites sample2;
                SearchRng rr{0xd305b2eb651b95aeULL};
                for(int z=0;z<ghost_cap;){
                    const int u=rr.next()%g.n;
                    if(sources.taken[u]||sample2.taken[u])continue;
                    sample2.add(u);++z;
                }
                I64 true_delta=0,ghost_delta=0;
                I64 vertex_delta[MAXV]{};
                for(int j=0;j<3;++j)if(best.mask[j]!=Packing::occupied(arm,j)){
                    const int d=pool.day[j];
                    I64 all_before=0,extra_before=0;
                    for(int u=0;u<g.n;++u){
                        const I64 q=system.full_sum(u,d);
                        all_before+=q;vertex_delta[u]-=q;
                        if(sample2.taken[u])extra_before+=q;
                    }
                    p.apply(x);
                    for(int u=0;u<g.n;++u){
                        const I64 q=system.full_sum(u,d);
                        true_delta+=q;vertex_delta[u]+=q;
                        if(sample2.taken[u])ghost_delta+=q;
                    }
                    p.undo(x);
                    true_delta-=all_before;ghost_delta-=extra_before;
                }
                ++trace_used;
                std::cerr<<"TRACE,"<<g.n<<','<<g.m<<','<<g.d<<','<<g.k<<','<<n<<','<<p.count<<','
                         <<best.delta<<','<<ghost_delta<<','<<true_delta;
                for(int u=0;u<g.n;++u)std::cerr<<','<<vertex_delta[u];
                std::cerr<<'\\n';
            }
'''+s[i:]
put('    SearchRng rng{0x6317052f841a96d3ULL};','    SearchRng rng{0x6317052f841a96d3ULL};\n    int trace_used=0;')
put('std::chrono::milliseconds(AHC017_FIXED_PROPOSALS?12000:AHC017_TOTAL_MS)','std::chrono::milliseconds(AHC017_FIXED_PROPOSALS?120000:AHC017_TOTAL_MS)')
a.out.write_text(s)
