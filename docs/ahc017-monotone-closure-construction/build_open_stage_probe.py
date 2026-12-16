#!/usr/bin/env python3
"""Small fixed-work real-tree shadow test for absence after a shared opener."""
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'cache_only.cpp').read_text()
a='namespace floor17 {\nstruct Floor'
assert s.count(a)==1
s=s.replace(a,(p/'open_stage_probe.inc').read_text()+'\n'+a)
a='''    Floor none{};
    Distances sys(g,x);'''
assert s.count(a)==1
s=s.replace(a,'''    Floor none{};
    std::vector<staged17::Seen> seen(AHC017_OPEN_STAGE_PROBE?r.m:0);
    SearchRng probe_rng{0xd7ff1e89628215efull};
    Distances sys(g,x);''')
a='''        ++stats.checked;price.guided+=guided;
        int date[2]'''
assert s.count(a)>=1
end=s.rindex(a)
s=s[:end]+s[end:].replace(a,'''        ++stats.checked;price.guided+=guided;
        if constexpr(AHC017_OPEN_STAGE_PROBE)if(p.swap&&p.a!=p.b){
            ++staged17::stat.swaps;
            auto& ref=seen[p.a];
            const unsigned same=1u<<p.db;
            if(ref.day!=p.da||ref.epoch!=timestamp[p.da])
                ref={timestamp[p.da],p.da,p.b,same};
            else{
                staged17::stat.repeated+=ref.last!=p.b;
                staged17::stat.repeated_B+=ref.last!=p.b&&(ref.partners&same);
                ref.last=p.b;ref.partners|=same;
            }
            if(probe_rng.next()%67==0){
                auto start=SearchClock::now();
                const auto e=g.e[p.b];
                ::Patch stage,original;UpdateStats unused;
                const int begin=probe_rng.next()%n;
                for(int z=0;z<4;++z){
                    const int i=(begin+z)%n;
                    const auto& old=cache[p.da*n+i];
                    x[p.a]=p.db;
                    sparse17::ledger(sys,old,p.da,p.a,-1,stage,unused);
                    assert(stage.connected);
                    const int* parents=stage.changed?stage.parent:old.parent;
                    const bool present=parents[e.a]==p.b||parents[e.b]==p.b;
                    const bool formerly=old.parent[e.a]==p.b||old.parent[e.b]==p.b;
                    ++staged17::stat.checks;
                    staged17::stat.unaffected+=!stage.changed;
                    if(!present){
                        ++staged17::stat.absent;
                        staged17::stat.new_absent+=formerly;
                        x[p.b]=p.da;
                        sparse17::ledger(sys,old,p.da,p.a,p.b,original,unused);
                        assert(original.connected&&stage.sum==original.sum);
                        if(staged17::stat.checks%19==0)assert(stage.sum==sys.full_sum(sites.source[i],p.da));
                        x[p.b]=p.db;
                    }
                    x[p.a]=p.da;
                }
                staged17::stat.ns+=std::chrono::duration_cast<std::chrono::nanoseconds>(SearchClock::now()-start).count();
            }
        }
        int date[2]''',1)
a='    std::uint64_t hash=1469598103934665603ULL;'
assert s.count(a)==1
s=s.replace(a,'''    const auto& sg=staged17::stat;
    std::cerr<<"stage_swaps="<<sg.swaps<<" stage_repeat="<<sg.repeated<<" stage_repeat_B="<<sg.repeated_B
             <<" stage_checks="<<sg.checks<<" stage_absent="<<sg.absent<<" stage_new_absent="<<sg.new_absent
             <<" stage_unaffected="<<sg.unaffected<<" stage_ns="<<sg.ns<<' ';
'''+a)
(p/'engine-open-stage-probe.cpp').write_text(s)
