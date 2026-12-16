from pathlib import Path
import sys
h=Path(__file__).resolve().parent
src,out=map(Path,sys.argv[1:3])
s=src.read_text();key='namespace floor17 {'
assert s.count(key)==1
s=s.replace(key,(h/'ghost17.inc').read_text()+'\n'+key)
i=s.index(key);pre,s=s[:i],s[i:]
def put(a,b):
 global s
 assert s.count(a)==1,a
 s=s.replace(a,b)
put('cut_screen17::Profile& proof,eligibility17::More& extra){',
    'cut_screen17::Profile& proof,eligibility17::More& extra,const std::vector<std::pair<int,int>>& xy,ghost17::Gate& diagnostics){')
put('''    I64 cost=stats.sampled_before;\n    for(''','''    I64 cost=stats.sampled_before;
    ghost17::Gate shadow(g,sys);
    const bool shadow_ok=shadow.initialize(xy,sites,stop);
    for(''')
put('''        if(!ok||abort||delta>0||(delta==0&&(rng.next()&3)!=0)){''','''        if(!ok||abort||delta>0||(shadow_ok?!shadow.favorable(date,opens,closes,delta):delta==0&&(rng.next()&3)!=0)){''')
put('''        change_load(load,p);++stats.accepted;cost+=delta;price.delta_guided+=guided?-delta:0;''','''        if(shadow_ok)shadow.accept(date);
        change_load(load,p);++stats.accepted;cost+=delta;price.delta_guided+=guided?-delta:0;''')
put('        if(delta<0)best=x;', '        if(delta<0||shadow_ok)best=x;')
put('''    stats.sampled_after=cost;
    return best;
}''','''    stats.sampled_after=cost;
    diagnostics.tried=shadow.tried;diagnostics.reject=shadow.reject;diagnostics.updated=shadow.updated;
    diagnostics.nanos=shadow.nanos;diagnostics.rejected_gain=shadow.rejected_gain;diagnostics.accepted_gain=shadow.accepted_gain;
    return best;
}''')
put('''        auto candidate=AHC017_USE_FLOOR?floor17::search(r,g,sources,start,cutoff,stats,ped,screen,eligibility)''',
    '''        Distances extra_dist(g,res);ghost17::Gate report(g,extra_dist);
        auto candidate=AHC017_USE_FLOOR?floor17::search(r,g,sources,start,cutoff,stats,ped,screen,eligibility,xy,report)''')
put('''        res=guard_output(g,sources,start,candidate,end,stats);
    }''',
    '''        res=guard_output(g,sources,start,candidate,end,stats);
#ifdef AHC017_DIAG
        std::cerr<<"ghost="<<report.tried<<" ghost_reject="<<report.reject<<" ghost_updates="<<report.updated
                 <<" ghost_ns="<<report.nanos<<" ghost_bad_delta="<<report.rejected_gain<<" ghost_gain="<<report.accepted_gain<<' ';
#endif
    }''')
out.write_text(pre+s)
