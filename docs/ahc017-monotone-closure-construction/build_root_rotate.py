#!/usr/bin/env python3
"""Replace, don't just add, active geographic roots at a search epoch boundary."""
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'cache_only.cpp').read_text()
needle='namespace floor17 {\nstruct Floor'
assert s.count(needle)==1
s=s.replace(needle,(p/'root_rotate.inc').read_text()+'\n'+needle)
lo=s.index('namespace floor17 {\nstruct Floor');hi=s.index('#ifndef AHC017_NO_MAIN',lo)
t=s[lo:hi]
def put(a,b):
 global t
 assert t.count(a)==1,(a,t.count(a))
 t=t.replace(a,b)
put('''const Graph& g,const Sites& sites,const std::vector<int>& start,
    TP stop,SearchStats& stats,sparse17::Profile& price,cut_screen17::Profile& proof,eligibility17::More& extra){''','''const Graph& g,const Sites& initial_sites,const std::vector<int>& start,
    TP stop,SearchStats& stats,sparse17::Profile& price,cut_screen17::Profile& proof,eligibility17::More& extra,
    const std::vector<std::pair<int,int>>& xy){
    Sites sites=initial_sites;
    rot17::participated=initial_sites;''')
put('''    Distances sys(g,x);
    for(int d=0;d<r.d;++d)''','''    Distances sys(g,x);
    std::vector<I64> initial(n),diff(n);
    for(int d=0;d<r.d;++d)''')
put('''        stats.sampled_before+=I64(sites.weight[i])*cache[d*n+i].sum;''','''        stats.sampled_before+=I64(sites.weight[i])*cache[d*n+i].sum;
        if constexpr(AHC017_ROTATE)initial[i]+=cache[d*n+i].sum;''')
put('''    I64 cost=stats.sampled_before;
    for(;AHC017_FIXED_PROPOSALS?stats.proposals<AHC017_FIXED_PROPOSALS:SearchClock::now()<stop;){''','''    I64 cost=stats.sampled_before;
    const auto begin=SearchClock::now(),middle=begin+(stop-begin)*57/100;
    bool rotated=false;
    for(;AHC017_FIXED_PROPOSALS?stats.proposals<AHC017_FIXED_PROPOSALS:SearchClock::now()<stop;){
        if constexpr(AHC017_ROTATE)if(!rotated&&((AHC017_FIXED_PROPOSALS?
             stats.proposals>=AHC017_FIXED_PROPOSALS*57/100:SearchClock::now()>=middle))){
            rotated=true;++rot17::stat.epochs;
            rot17::phase=best;
            for(int d=0;d<r.d;++d)for(int i=0;i<n;++i)diff[i]+=cache[d*n+i].sum;
            for(int i=0;i<n;++i)diff[i]-=initial[i];
            auto next=sites;
            if constexpr(AHC017_ROTATE>=2)next=rot17::alternate(sites,diff,xy,g,AHC017_ROTATE);
            I64 rebuild=0.;
            for(int i=0;i<n;++i){
                const bool changed=sites.source[i]!=next.source[i];
                if(changed)++rot17::stat.changed;
                for(int d=0;d<r.d;++d){
                    if(changed){
                        if(SearchClock::now()+std::chrono::milliseconds(4)>=stop||
                           !sys.initialize(cache[d*n+i],next.source[i],d))return best;
                        ++rot17::stat.rebuilds;
                    }
                    rebuild+=I64(next.weight[i])*cache[d*n+i].sum;
                }
                rot17::participated.taken[next.source[i]]=true;
            }
            rot17::stat.score_delta+=rebuild-cost;
            sites=next;cost=rebuild;
            if(AHC017_ROTATE>=2&&rot17::stat.changed){
                for(int d=0;d<r.d;++d)++timestamp[d];
                best=x;
            }
        }''')
s=s[:lo]+t+s[hi:]
a='floor17::search(r,g,sources,start,cutoff,stats,ped,screen,eligibility)'
assert s.count(a)==1
s=s.replace(a,a[:-1]+',xy)')
a='''        res=guard_output(g,sources,start,candidate,end,stats);'''
assert s.count(a)==1
s=s.replace(a,'''        if constexpr(AHC017_ROTATE)res=rot17::guard(g,sources,start,candidate,end,stats);
        else res=guard_output(g,sources,start,candidate,end,stats);''')
a='''    std::uint64_t hash=1469598103934665603ULL;'''
assert s.count(a)==1
s=s.replace(a,'''    const auto& r2=rot17::stat;
    std::cerr<<"rotation="<<r2.epochs<<" rotated_roots="<<r2.changed<<" rot_build="<<r2.rebuilds
             <<" fork_guard="<<r2.fork_guard<<" rot_winner="<<r2.winner<<" rot_shift="<<r2.score_delta<<' ';
'''+a)
(p/'engine-root-rotate.cpp').write_text(s)
